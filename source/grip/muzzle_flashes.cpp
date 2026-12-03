#include "grip/muzzle_flashes.h"

#include "engine/forms.h"
#include "engine/game_time.h"
#include "engine/muzzle_flash.h"

#include <cstdint>
#include <vector>

namespace sdg::grip {

	namespace {

		// A tracked muzzle flash event.
		struct TrackedFlash {
			std::uint32_t actorID = 0;
			float lastClock = 0.0f;  // Clock after the last look, showing whether the engine updated the flash since
			bool isNew = true;  // Presented this frame
		};

		// Thread: Main
		std::vector<TrackedFlash> g_flashes;

		// Updates a tracked muzzle flash.
		// Returns true when the flash is done or was removed.
		bool UpdateFlash(TrackedFlash& flash, float secondsPassed) {
			void* actor = engine::LookupForm(flash.actorID);

			if (!actor) {
				return true;
			}

			void* muzzleFlash = engine::GetMuzzleFlash(actor);

			if (!muzzleFlash || !engine::IsMuzzleFlashOn(muzzleFlash)) {
				return true;
			}

			// Main loop message happens before engine actor updates.
			// If update for muzzle flash runs again here, flash will be shortened by one frame.
			if (flash.isNew) {
				flash.isNew = false;
				flash.lastClock = engine::GetMuzzleFlashClock(muzzleFlash);

				return false;
			}

			// If a flash was skipped, update it now.
			if (engine::GetMuzzleFlashClock(muzzleFlash) == flash.lastClock) {
				engine::UpdateMuzzleFlash(muzzleFlash, secondsPassed, actor);
			}

			flash.lastClock = engine::GetMuzzleFlashClock(muzzleFlash);
			bool didEndFlash = !engine::IsMuzzleFlashOn(muzzleFlash);

			return didEndFlash;
		}

	}

	// Clears leftover cooldown of an actor's muzzle flash.
	//
	// Thread: Main
	void ReadyMuzzleFlash(void* actor) {
		void* muzzleFlash = engine::GetMuzzleFlash(actor);

		if (muzzleFlash && !engine::IsMuzzleFlashOn(muzzleFlash) && engine::GetMuzzleFlashClock(muzzleFlash) > 0.0f) {
			engine::SetMuzzleFlashClock(muzzleFlash, 0.0f);
		}
	}

	// Tracks the muzzle flash of an actor that just fired.
	// Returns true if muzzle flash is on.
	//
	// Thread: Main
	bool TrackMuzzleFlash(void* actor) {
		void* muzzleFlash = engine::GetMuzzleFlash(actor);

		if (!muzzleFlash || !engine::IsMuzzleFlashOn(muzzleFlash)) {
			return false;
		}

		const std::uint32_t actorID = engine::GetFormID(actor);
		const float clock = engine::GetMuzzleFlashClock(muzzleFlash);

		for (TrackedFlash& flash : g_flashes) {
			if (flash.actorID == actorID) {
				flash.lastClock = clock;
				flash.isNew = true;

				return true;
			}
		}

		g_flashes.push_back({actorID, clock, true});

		return true;
	}

	// Advances tracked muzzle flashes.
	//
	// Thread: Main
	void UpdateMuzzleFlashes() {
		if (g_flashes.empty()) {
			return;
		}

		const float secondsPassed = engine::GetSecondsPassed();
		
		std::erase_if(g_flashes, [secondsPassed](TrackedFlash& flash) { 
			return UpdateFlash(flash, secondsPassed); 
		});
	}

	// Forgets all tracked muzzle flashes.
	//
	// Thread: Main
	void ClearMuzzleFlashes() {
		g_flashes.clear();
	}

}
