# 13: `input` on flat: keyboard, mouse, cursor, gamepad, typed text

Status: ready-for-agent
Type: task

## Why

Fallout's `input` only drives VR (`device='vrTrackedSet'`, at the OpenVR boundary). On flat a test cannot press a
key: open the Pip-Boy (Tab), a mod's hotkey, menu navigation, or fire (mouse left). The console covers some of it,
not hotkeys or menu input.

The first user is F4VR-Mods-Config's flat e2e tests (`tests/e2e/test_flat.py`), which need to press real keys, move
the cursor and use a gamepad the way `test_controllers.py` drives VR's controllers. Its flat menu (F4VR-CommonFramework,
`external/F4VR-CommonFramework`; read `src/core/imgui/README.md`, "Input on flat" and "A window on flat") reads input
from three places, so devbench must drive all three:

| What                                                                                                                | Read from                                                                                                                            | devbench must                                 |
| ------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------ | --------------------------------------------- |
| Hotkeys (`sOpenMenuKey`, `sOpenMenuPad`, `sMinimizeMenuKey`), Esc, mouse buttons, wheel, gamepad buttons and sticks | the game's input event queue: `ButtonEvent` / `ThumbstickEvent` in `src/flat/game/GameInput.cpp`                                     | queue events, the gamepad's too               |
| The cursor                                                                                                          | `RE::MenuCursor` `cursorPosX/Y` in `src/flat/imgui/InputSourceFlat.cpp` (the gamepad stick moves it with `MenuCursor::SetCursorPos`) | queue mouse moves, or set the cursor position |
| Typed text and a text field's keys                                                                                  | the game window's `WM_KEYDOWN` / `WM_CHAR` through the framework's window hook, `src/core/imgui/ImGuiWindowKeys.cpp`                 | post messages to the game window              |

Mods Config behavior the tests should then cover: the window moved and resized with the mouse (writes its place and
size), the minimized badge, the open and minimize keys, a hotkey row picking a key or chord (today the sweep skips
hotkeys), the MCM Hotkeys entry (`ModsConfigFO4_McmHotkeys`) and its bound-only setting, the pause menu's Settings
entry (`bPauseMenuEntry`), gamepad navigation.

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

The cursor, the gamepad and typed text extend the contract the same way (owned holds for gamepad buttons and
sticks, one-shot moves and text); their shape is decided when they are built, in that order.

## Where to inject (resolved 2026-12-09)

Fallout 4 has a `BSInputEventQueue` too, now in CommonLibF4VR (`RE/Bethesda/BSInputEventQueue.h`, commit `505e842`):
`GetSingleton`, `AddButtonEvent`, `AddCharEvent`, `AddMouseMoveEvent`, `AddCursorMoveEvent`, `AddThumbstickEvent`,
with IDs for 1.10.163, 1.10.984 and 1.11.x and checked VR offsets. Found in the binaries, not yet run in game:

- The queue is not reset per frame as Skyrim's is. Each `BSInputEventReceiver` (`MenuControls`, `PlayerControls`,
  `PlayerCamera`, `MenuCursor`) keeps the time code of the last event it handled (`currInputTimeCount`) and is given
  every newer one (`StartInputProcessing`, under the queue's lock). An event queued from devbench's main-thread drain
  (`Main::OnIdle`) reaches every receiver on its next pass, so no poll hook is needed.
- Events are pooled per type (30 button, 6 thumbstick, 3 mouse-move events; more character events on 1.11.x), and a
  full pool reuses its oldest event. A held key is queued again each frame with a growing `heldDownSecs`, as Skyrim's
  `g_repeatingKeys` does.
- The layout differs between 1.10.x, 1.11.x and VR: use the functions, never the fields.
- `MenuCursor` is a receiver itself, so queued mouse moves should move the cursor as real ones do;
  `MenuCursor::SetCursorPos` places it absolutely.

## Open questions (answer in game)

1. **Menus**: Scaleform menus take input through `MenuControls`, a receiver of the same queue, so a queued key
   should reach the Pip-Boy as it reaches the world. Check both.
2. **Gamepad with none connected**: whether the game takes queued gamepad events (and switches its UI to gamepad)
   when no real gamepad is connected or `bGamepadEnable` is off.
3. **VR**: the desktop keyboard works in FO4VR and `AddButtonEvent` is the same there. Decide whether the keyboard
   device answers on VR too (likely yes) or 501s.

## Done when

- `tap Tab` opens the Pip-Boy on flat AE; `down W` for 1 s walks forward and releases; `mouseLeft` fires a drawn
  weapon; a hotkey of an installed mod triggers.
- The cursor moves to a given position, in a menu and over Mods Config's window, and a drag moves that window.
- A gamepad button press and a stick deflection navigate a menu; Mods Config's `sOpenMenuPad` opens it.
- Typed text reaches a focused Mods Config text field, and the console's.
- Owner leases, expiry and load-time release work; the pure part is unit-tested in core.
- `capabilities` reports each device on flat; schema, bridge fallback, Python client helpers, FALLOUT4.md updated.
