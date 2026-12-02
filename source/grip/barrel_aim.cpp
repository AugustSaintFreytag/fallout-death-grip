#include "grip/barrel_aim.h"

#include "config/settings.h"
#include "engine/actors.h"
#include "engine/scene.h"
#include "engine/weapons.h"
#include "utils/random.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace sdg::grip {

	namespace {

		constexpr float kRadiansPerDegree = std::numbers::pi_v<float> / 180.0f;

		// Local axis of a weapon's ProjectileNode that points out of the barrel: +Y (0-2 = X, Y, Z).
		// Confirmed in game on 2026-11-02.
		constexpr int kBarrelAxis = 1;

		Vector3 GetBarrelDirection(void* projectileNode) {
			return Normalize(engine::GetWorldAxis(projectileNode, kBarrelAxis));
		}

		ProjectileAngles GetAnglesFromDirection(const Vector3& direction) {
			// Positive pitch points down, like an actor looking down. Unverified.
			ProjectileAngles angles;
			angles.rotationZ = std::atan2(direction.x, direction.y);
			angles.rotationX = -std::asin(std::clamp(direction.z, -1.0f, 1.0f));

			return angles;
		}

	}

	// Reads the muzzle position, direction, and spread of the gun an actor holds.
	// Returns false without a projectile node.
	//
	// Thread: Main
	bool TryGetBarrelAim(void* actor, void* weapon, BarrelAim& barrelAim) {
		void* projectileNode = engine::GetProjectileNode(actor);

		if (!projectileNode) {
			return false;
		}

		barrelAim.position = engine::GetWorldPosition(projectileNode);
		barrelAim.direction = GetBarrelDirection(projectileNode);

		// Weapon spread plus extra spread from the settings.
		barrelAim.spread = engine::GetSpread(weapon) + config::Get().discharge.extraSpread;

		return Length(barrelAim.direction) > 0.0f;
	}

	// Returns the angles for one projectile along the barrel, scattered at random within the spread.
	//
	// Thread: Main
	ProjectileAngles ScatterShot(const BarrelAim& barrelAim) {
		ProjectileAngles angles = GetAnglesFromDirection(barrelAim.direction);

		// The square root makes shots uniform over the spread disc.
		const float scatterRadius = barrelAim.spread * kRadiansPerDegree * std::sqrt(random::Range(0.0f, 1.0f));
		const float scatterTurn = random::Range(0.0f, 2.0f * std::numbers::pi_v<float>);

		angles.rotationZ += scatterRadius * std::cos(scatterTurn);
		angles.rotationX += scatterRadius * std::sin(scatterTurn);

		return angles;
	}

	// Returns the flight direction for the given projectile angles.
	Vector3 DirectionFromAngles(const ProjectileAngles& angles) {
		const float horizontal = std::cos(angles.rotationX);

		return {std::sin(angles.rotationZ) * horizontal, std::cos(angles.rotationZ) * horizontal, -std::sin(angles.rotationX)};
	}

}
