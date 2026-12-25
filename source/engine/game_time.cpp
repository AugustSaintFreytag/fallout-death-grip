#include "engine/game_time.h"

#include "engine/addresses.h"
#include "engine/forms.h"
#include "utils/memory.h"

#include <cstdint>

namespace sdg::engine {

	// Returns the game seconds of the last frame.
	//
	// Thread: Main
	float GetSecondsPassed() {
		// Slow motion scales the value, like in VATS and kill cams. Menus are unverified.
		return mem::Field<float>(reinterpret_cast<void*>(kTimeGlobal), kTimer_SecondsPassed);
	}

	// Returns true while VATS plays back its actions.
	//
	// Thread: Main
	bool IsInVATSPlayback() {
		return mem::Field<std::uint32_t>(reinterpret_cast<void*>(kVATS), kVATS_Mode) == kVATSMode_Playback;
	}

	// Returns the seconds left of the slow motion camera of the player, 0 or less if it is not running.
	//
	// Thread: Main
	float GetSlowMotionTimer() {
		return mem::Field<float>(GetPlayer(), kPlayer_SlowMotionTimer);
	}

}
