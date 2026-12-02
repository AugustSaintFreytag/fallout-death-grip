#include "grip/muzzle_flashes.h"

#include "engine/forms.h"
#include "engine/game_time.h"
#include "engine/muzzle_flash.h"

#include <cstdint>
#include <vector>

namespace sdg::grip {

	namespace {

		// Muzzle flash of a dead actor that fired.
		struct TrackedFlash {
			std::uint32_t actorID = 0;
			float lastClock = 0.0f;  // Clock after the last look, showing whether the engine updated the flash since
		};

		// Thread: Main
		std::vector<TrackedFlash> g_flashes;

		// Updates a tracked muzzle flash.
		// Returns true when the flash is over or gone.
		bool UpdateFlash(TrackedFlash& flash, float secondsPassed) {
			void* actor = engine::LookupForm(flash.actorID);

			if (!actor) {
				return true;
			}

			void* muzzleFlash = engine::GetMuzzleFlash(actor);

			if (!muzzleFlash || !engine::IsMuzzleFlashOn(muzzleFlash)) {
				return true;
			}

			// A flash that the engine skipped updating would stay on, so update the flash here.
			if (engine::GetMuzzleFlashClock(muzzleFlash) == flash.lastClock) {
				engine::UpdateMuzzleFlash(muzzleFlash, secondsPassed, actor);
			}

			flash.lastClock = engine::GetMuzzleFlashClock(muzzleFlash);

			return !engine::IsMuzzleFlashOn(muzzleFlash);
		}

	}

	// Tracks the muzzle flash of an actor that just fired.
	//
	// Thread: Main
	void TrackMuzzleFlash(void* actor) {
		void* muzzleFlash = engine::GetMuzzleFlash(actor);

		if (!muzzleFlash || !engine::IsMuzzleFlashOn(muzzleFlash)) {
			return;
		}

		const std::uint32_t actorID = engine::GetFormID(actor);
		const float clock = engine::GetMuzzleFlashClock(muzzleFlash);

		for (TrackedFlash& flash : g_flashes) {
			if (flash.actorID == actorID) {
				flash.lastClock = clock;

				return;
			}
		}

		g_flashes.push_back({actorID, clock});
	}

	// Advances tracked muzzle flashes that the engine did not update since the last frame.
	//
	// Thread: Main
	void UpdateMuzzleFlashes() {
		if (g_flashes.empty()) {
			return;
		}

		const float secondsPassed = engine::GetSecondsPassed();

		std::erase_if(g_flashes, [secondsPassed](TrackedFlash& flash) { return UpdateFlash(flash, secondsPassed); });
	}

	// Forgets all tracked muzzle flashes.
	//
	// Thread: Main
	void ClearMuzzleFlashes() {
		g_flashes.clear();
	}

}
