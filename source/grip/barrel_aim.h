#pragma once

#include "utils/vector3.h"

namespace sdg::grip {

	// Muzzle of a gripped gun with shot origin, direction, and spread.
	struct BarrelAim {
		Vector3 position;
		Vector3 direction;  // Unit length
		float spread = 0.0f;  // Degrees
	};

	// Projectile rotation in radians. Z is the heading, X the pitch.
	struct ProjectileAngles {
		float rotationZ = 0.0f;
		float rotationX = 0.0f;
	};

	bool TryGetBarrelAim(void* actor, void* weapon, BarrelAim& barrelAim);

	ProjectileAngles ScatterShot(const BarrelAim& barrelAim);

	Vector3 DirectionFromAngles(const ProjectileAngles& angles);

}
