#include "grip/discharge.h"

#include "config/settings.h"
#include "engine/weapons.h"
#include "utils/random.h"

#include <algorithm>

namespace sdg::grip {

	namespace {

		// Shots per second for automatic weapon records without a fire rate.
		constexpr float kFallbackAutomaticRate = 10.0f;

		// Minimum seconds between shots, even for extreme fire rates.
		constexpr float kMinInterval = 0.03f;

		// Maximum seconds between shots.
		constexpr float kMaxInterval = 1.0f;

		float GetSecondsPerShot(void* weapon) {
			float fireRate = engine::GetFireRate(weapon);

			if (fireRate <= 0.0f) {
				fireRate = kFallbackAutomaticRate;
			}

			return std::clamp(1.0f / fireRate, kMinInterval, kMaxInterval);
		}

		// Decides whether a gripped gun fires and returns the reason for the log.
		bool RollDischarge(bool wasInCombat, const char*& decision) {
			const config::Settings& settings = config::Get();

			if (settings.debug.forceDischarge) {
				decision = "forced";

				return true;
			}

			if (settings.discharge.combatOnly && !wasInCombat) {
				decision = "not in combat";

				return false;
			}

			const bool chancePassed = random::RollChance(settings.discharge.chance);
			decision = chancePassed ? "chance passed" : "chance failed";

			return chancePassed;
		}

	}

	// Plans the shots a gripped gun fires, by weapon type.
	// Returns a plan without shots if the roll fails.
	//
	// Thread: Main
	Discharge PlanDischarge(void* weapon, bool wasInCombat) {
		const config::DischargeSettings& settings = config::Get().discharge;
		Discharge discharge;

		if (!RollDischarge(wasInCombat, discharge.decision)) {
			return discharge;
		}

		discharge.firstShotTime = random::Range(settings.minFirstShotDelay, settings.maxFirstShotDelay);

		// Automatic weapons can fire burst, others are assumed semi and fire once.

		if (engine::IsAutomatic(weapon)) {
			discharge.numberOfShots = random::Range(settings.minBurst, settings.maxBurst);
			discharge.interval = GetSecondsPerShot(weapon);
		} else {
			discharge.numberOfShots = 1;
		}

		return discharge;
	}

}
