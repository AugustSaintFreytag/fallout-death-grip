#pragma once

#include "utils/vector3.h"

namespace sdg::debug {

	void TrackShot(void* projectile, const Vector3& origin, const Vector3& direction);

	void UpdateShotProbe();

	void ClearShotProbe();

}
