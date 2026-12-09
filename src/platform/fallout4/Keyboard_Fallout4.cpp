#include "core/KeyboardHost.h"
#include "core/ToolRegistry.h"

// The keyboard seam on Fallout 4: not wired to the game yet, so the keyboard device reports not ready.
namespace dvb::kbhost
{
	bool Ready() { return false; }

	const char* NotReadyReason() { return "keyboard input is not available on Fallout 4 yet"; }

	const char* Injection() { return "none"; }

	std::future<json> QueueButton(const KeyboardLease&, bool, float)
	{
		throw ToolError(503, NotReadyReason());
	}

	void CutRepeats(std::uint64_t) noexcept {}

	std::int64_t GameNowMs() { return 0; }

	bool SleepGameMs(int) { return true; }
}
