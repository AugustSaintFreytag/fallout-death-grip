#pragma once

#include "utils/vector3.h"

#include <cstdint>
#include <vector>

namespace sdg::engine {

	void* GetWorldObject(void* object);
	std::vector<void*> GetBodyNodes(void* node);
	std::vector<void*> GetWorldObjects(void* node);

	std::uint32_t GetFilterInfo(void* worldObject);
	void SetFilterInfo(void* worldObject, std::uint32_t filterInfo);

	// Motion of a rigid body, in Havok units per second and radians per second, world space.
	struct BodyVelocity {
		Vector3 linear;
		Vector3 angular;
	};

	bool IsRigidBody(void* worldObject);
	bool IsMobile(void* worldObject);
	BodyVelocity GetVelocity(void* worldObject);
	void SetVelocity(void* worldObject, const BodyVelocity& velocity);
	void ApplyLinearImpulse(void* worldObject, const Vector3& impulse);

	std::uint32_t GetSystemGroup(std::uint32_t filterInfo);
	std::uint32_t WithSystemGroup(std::uint32_t filterInfo, std::uint32_t systemGroup);
	bool IsBipedLayer(std::uint32_t filterInfo);

}
