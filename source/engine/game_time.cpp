#include "engine/game_time.h"

#include "engine/addresses.h"
#include "utils/memory.h"

namespace sdg::engine {

	// Returns the game seconds of the last frame.
	//
	// Thread: Main
	float GetSecondsPassed() {
		// Slow motion scales the value, like in VATS and kill cams. Menus are unverified.
		return mem::Field<float>(reinterpret_cast<void*>(kTimeGlobal), kTimer_SecondsPassed);
	}

}
