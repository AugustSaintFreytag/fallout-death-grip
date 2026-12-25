#pragma once

namespace sdg::grip {

	// Circumstance of a death that sets the chance for a gripped gun to fire.
	enum class DischargeSituation {
		Standard,
		VATS,
		KillCam
	};

	float GetChanceInSituation(DischargeSituation situation);

	bool RollDischarge(DischargeSituation situation, const char*& decision);

}
