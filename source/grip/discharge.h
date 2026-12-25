#pragma once

#include "grip/discharge_roll.h"

namespace sdg::grip {

	// Plan of the shots a gripped gun fires, with times in game seconds since death.
	struct Discharge {
		int numberOfShots = 0;
		float firstShotTime = 0.0f;
		float interval = 0.0f;
		const char* decision = "";  // Outcome of discharge roll
	};

	Discharge PlanDischarge(void* weapon, DischargeSituation situation);

}
