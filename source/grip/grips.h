#pragma once

namespace sdg::grip {

	bool TryBeginGrip(void* actor);

	void UpdateGrips();

	void ReleaseAllGrips();

	void ClearGrips();

}
