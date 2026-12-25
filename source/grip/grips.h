#pragma once

#include "grip/discharge_roll.h"

namespace sdg::grip {

	bool TryBeginGrip(void* actor);

	void ReplanDischarge(void* actor, DischargeSituation situation);

	void UpdateGrips();

	void ReleaseAllGrips();

	void ClearGrips();

}
