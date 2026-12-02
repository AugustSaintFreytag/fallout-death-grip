#pragma once

#include "utils/vector3.h"

namespace sdg::engine {

	Vector3 GetWorldPosition(void* node);
	Vector3 GetWorldAxis(void* node, int axisIndex);
	void* GetParent(void* node);
	bool HasParent(void* node);
	bool TryGetWorldBound(void* node, Vector3& center, float& radius);

}
