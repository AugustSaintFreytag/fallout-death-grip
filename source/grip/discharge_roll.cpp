#include "grip/discharge_roll.h"

#include "config/settings.h"
#include "utils/random.h"

#include <cstddef>

namespace sdg::grip {

	// Returns the chance in percent for a gripped gun to fire in a situation.
	//
	// Thread: Main
	float GetChanceInSituation(DischargeSituation situation) {
		const config::DischargeSettings& settings = config::Get().discharge;

		switch (situation) {
		case DischargeSituation::VATS:
			return settings.chanceInVATS;

		case DischargeSituation::KillCam:
			return settings.chanceInKillCam;

		case DischargeSituation::Standard:
			break;
		}

		return settings.chance;
	}

	// Rolls whether a gripped gun fires in a situation.
	// Returns true if gun fires, with decision set to outcome of roll.
	//
	// Thread: Main
	bool RollDischarge(DischargeSituation situation, const char*& decision) {
		// Indexed by situation.
		const char* const passedDecisions[] = {"chance passed", "chance passed (VATS)", "chance passed (kill cam)"};
		const char* const failedDecisions[] = {"chance failed", "chance failed (VATS)", "chance failed (kill cam)"};

		if (config::Get().debug.forceDischarge) {
			decision = "forced";

			return true;
		}

		const std::size_t situationIndex = static_cast<std::size_t>(situation);

		if (!random::RollChance(GetChanceInSituation(situation))) {
			decision = failedDecisions[situationIndex];

			return false;
		}

		decision = passedDecisions[situationIndex];

		return true;
	}

}
