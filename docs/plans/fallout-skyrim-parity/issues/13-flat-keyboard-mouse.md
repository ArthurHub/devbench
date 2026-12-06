# 13: `input device='keyboard'` (and mouse) on flat

Status: needs-info
Type: task

## Why

Fallout's `input` only drives VR (`device='vrTrackedSet'`, at the OpenVR boundary). On flat a test cannot press a
key: open the Pip-Boy (Tab), a mod's hotkey, menu navigation, or fire (mouse left). The console covers some of it,
not hotkeys or menu input.

## Contract (Skyrim's, keep it)

Contract v1, `device='keyboard'`: `capabilities` (contract version, readiness, the key catalog: name →
DirectInput scan code, plus `mouseLeft` / `mouseRight` / `mouseMiddle` as codes 256-258), `status` (held keys
with owner and lease), `down` (an owned, bounded hold, `maxHoldMs` default 5000, released on expiry; the same
owner again is idempotent, another owner 409), `up`, `tap` (`durationMs` default 50), `sequence` (a prevalidated,
balanced list of tap / down / up / wait; nothing is injected if it does not balance), `releaseAll` (this owner's
keys). Owned keys are released on load and new game; `input.keyboard` events for accepted transitions. Skyrim:
`src/platform/skyrim/KeyboardInput.cpp` (974 lines). It injects through Skyrim's `BSInputEventQueue`
(`AddButtonEvent`), not `SendInput`, so window focus does not matter.

Keep the lease and ownership logic shared: if it is not already in `src/core/`, move the pure part (holds,
leases, sequence validation) there first, with tests, so Skyrim and Fallout use one implementation. The VR
`vrTrackedSet` code went the same way (`core/VRInput.cpp`).

## Open questions (why needs-info)

1. **Where to inject on Fallout.** CommonLibF4VR has no `BSInputEventQueue`. It has `BSInputDeviceManager`,
   `InputEvent.h` (`ButtonEvent`), `BSInputEventReceiver` and `PlayerControls`. Find how Fallout builds a frame's
   input event list (the keyboard device's poll fills a queue that `BSInputEventReceiver::PerformInputProcessing`
   or the menu system consumes) and where an extra `ButtonEvent` can be appended per frame with correct
   `heldDownSecs`. Read F4SE's and community mods' input injection first (the Modding-Reference Fallout 4 library,
   skill `fallout4-feature`; RE library for the input pipeline). Then map the queue or the append point in
   CommonLibF4VR with OG, NG and AE IDs.
2. **Menus**: Fallout menus take input through the same event path or through Scaleform's own key handling? A
   key that works in the world may not reach the Pip-Boy; test both.
3. **VR**: keyboard events on VR are rare but real (the desktop keyboard works in FO4VR). Decide whether the
   keyboard device answers on VR too (likely yes, same pipeline) or 501s.

## Done when

- `tap Tab` opens the Pip-Boy on flat AE; `down W` for 1 s walks forward and releases; `mouseLeft` fires a drawn
  weapon; a hotkey of an installed mod triggers.
- Owner leases, expiry and load-time release work; the pure part is unit-tested in core.
- `capabilities` reports keyboard on flat; schema, fallback, FALLOUT4.md updated.
