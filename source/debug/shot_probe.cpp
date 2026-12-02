#include "debug/shot_probe.h"

#include "config/settings.h"
#include "engine/forms.h"
#include "utils/log.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <vector>

namespace sdg::debug {

	namespace {

		// Maximum number of frames to follow a projectile in flight.
		constexpr int kNumberOfFramesToFollow = 3;

		// Minimum flight distance accepted to measure direction, in game units.
		constexpr float kMinFlightDistance = 8.0f;

		struct TrackedShot {
			std::uint32_t projectileID = 0;
			Vector3 origin;
			Vector3 direction;
			int numberOfFrames = 0;
		};

		// Thread: Main
		std::vector<TrackedShot> g_shots;

		float GetAngleBetween(const Vector3& left, const Vector3& right) {
			const float cosine = std::clamp(Dot(Normalize(left), Normalize(right)), -1.0f, 1.0f);
			return std::acos(cosine) * 180.0f / std::numbers::pi_v<float>;
		}

		// Logs how far a tracked projectile flew from its spawn direction.
		// Returns true once measuring is finished.
		bool MeasureShot(TrackedShot& shot) {
			void* projectile = engine::LookupForm(shot.projectileID);

			if (!projectile) {
				SDG_LOG("Shot %08X: Gone after %d frames.", shot.projectileID, shot.numberOfFrames);
				return true;
			}

			if (++shot.numberOfFrames < kNumberOfFramesToFollow) {
				return false;
			}

			const Vector3 flight = engine::GetPosition(projectile) - shot.origin;
			const float flightDistance = Length(flight);

			if (flightDistance < kMinFlightDistance) {
				SDG_LOG("Shot %08X: Moved %.1f units in %d frames.", shot.projectileID, flightDistance, shot.numberOfFrames);
				return true;
			}

			const Vector3 flightDirection = Normalize(flight);

			SDG_LOG("Shot %08X: Flight (%.2f, %.2f, %.2f) is %.1f degrees off spawn direction (%.2f, %.2f, %.2f).", shot.projectileID, flightDirection.x, flightDirection.y, flightDirection.z, GetAngleBetween(flight, shot.direction), shot.direction.x, shot.direction.y, shot.direction.z);
			return true;
		}

	}

	// Logs a projectile spawned by a gripped gun and follows the flight of the projectile.
	//
	// Thread: Main
	void TrackShot(void* projectile, const Vector3& origin, const Vector3& direction) {
		if (!config::Get().debug.logShots) {
			return;
		}

		const std::uint32_t projectileID = engine::GetFormID(projectile);

		SDG_LOG("Shot %08X: Spawned at (%.1f, %.1f, %.1f) toward (%.2f, %.2f, %.2f).", projectileID, origin.x, origin.y, origin.z, direction.x, direction.y, direction.z);

		if (!projectile) {
			return;
		}

		g_shots.push_back({projectileID, origin, direction, 0});
	}

	// Thread: Main
	void UpdateShotProbe() {
		std::erase_if(g_shots, MeasureShot);
	}

	// Thread: Main
	void ClearShotProbe() {
		g_shots.clear();
	}

}
