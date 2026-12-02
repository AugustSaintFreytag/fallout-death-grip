#include "engine/scene.h"

#include "engine/addresses.h"
#include "utils/memory.h"

namespace sdg::engine {

	using mem::Field;

	Vector3 GetWorldPosition(void* node) {
		return Field<Vector3>(node, kNiObject_WorldTranslate);
	}

	// Returns the given local axis of a node in world space (0 = X, 1 = Y, 2 = Z).
	Vector3 GetWorldAxis(void* node, int axisIndex) {
		const float* rotation = &Field<float>(node, kNiObject_WorldRotate);

		// The world rotation is row major and maps local to world, so a local axis is a matrix column.
		return {rotation[axisIndex], rotation[3 + axisIndex], rotation[6 + axisIndex]};
	}

	void* GetParent(void* node) {
		return Field<void*>(node, kNiObject_Parent);
	}

	bool HasParent(void* node) {
		return GetParent(node) != nullptr;
	}

	// Reads the bounding sphere of a node and everything below, in world space.
	// Returns false without a bounding sphere.
	bool TryGetWorldBound(void* node, Vector3& center, float& radius) {
		void* bound = Field<void*>(node, kNiObject_WorldBound);

		if (!bound) {
			return false;
		}

		center = Field<Vector3>(bound, kNiBound_Center);
		radius = Field<float>(bound, kNiBound_Radius);

		return true;
	}

}
