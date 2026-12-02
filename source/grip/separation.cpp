#include "grip/separation.h"

#include "config/settings.h"
#include "engine/actors.h"
#include "engine/forms.h"
#include "engine/game_time.h"
#include "engine/havok.h"
#include "engine/scene.h"
#include "utils/log.h"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <vector>

namespace sdg::grip {

	namespace {

		// Maximum seconds to wait for the geometry of a dropped weapon before bailing.
		constexpr float kMaxWaitFor3D = 1.0f;

		// Share of the nudge that goes up. The remainder points away from the body.
		constexpr float kNudgeLift = 0.3f;

		// Distance from a bone line to a potentially reachable limb, in game units.
		constexpr float kLimbReach = 15.0f;

		// Nodes to walk up from the projectile node to the hand (weapon geometry, weapon bone, hand).
		constexpr int kMaxHandSearchDepth = 8;

		struct BoneLine {
			Vector3 start;
			Vector3 end;
		};

		struct Separation {
			std::uint32_t weaponID = 0;
			std::uint32_t actorID = 0;
			std::uint32_t systemGroup = 0;  // System group of the ragdoll, 0 = not found
			Vector3 nudgeDirection;
			std::optional<engine::BodyVelocity> handVelocity;  // Velocity of the ragdoll body that held the weapon
			float elapsed = 0.0f;  // Game seconds
			bool applied = false;
			bool waitingForClearance = false;
			std::vector<std::uint32_t> originalFilterInfo;  // Per world object, in tree order
		};

		// Thread: Main
		std::vector<Separation> g_separations;

		// Returns the system group of the ragdoll of an actor, or 0 without one.
		std::uint32_t FindRagdollGroup(void* actor) {
			for (void* worldObject : engine::GetWorldObjects(engine::Get3D(actor))) {
				const std::uint32_t filterInfo = engine::GetFilterInfo(worldObject);

				if (engine::IsBipedLayer(filterInfo) && engine::GetSystemGroup(filterInfo)) {
					return engine::GetSystemGroup(filterInfo);
				}
			}

			return 0;
		}

		bool IsRagdollBody(void* bodyNode, std::uint32_t systemGroup) {
			const std::uint32_t filterInfo = engine::GetFilterInfo(engine::GetWorldObject(bodyNode));

			return engine::IsBipedLayer(filterInfo) && engine::GetSystemGroup(filterInfo) == systemGroup;
		}

		// Returns the 3D of the weapon of a separation, or null if not loaded.
		void* GetWeapon3D(const Separation& separation) {
			void* weapon = engine::LookupForm(separation.weaponID);

			if (!weapon) {
				return nullptr;
			}

			return engine::Get3D(weapon);
		}

		// Returns the bone lines of the ragdoll of an actor.
		std::vector<BoneLine> GetBoneLines(void* actor, std::uint32_t systemGroup) {
			std::vector<void*> bodyNodes = engine::GetBodyNodes(engine::Get3D(actor));
			std::erase_if(bodyNodes, [systemGroup](void* bodyNode) { return !IsRagdollBody(bodyNode, systemGroup); });

			std::vector<BoneLine> boneLines;

			for (void* bodyNode : bodyNodes) {
				const Vector3 joint = engine::GetWorldPosition(bodyNode);

				// Each bone runs from the closest ragdoll body above. 
				// Root has none and stays a single point.
				BoneLine boneLine = {joint, joint};

				for (void* node = engine::GetParent(bodyNode); node; node = engine::GetParent(node)) {
					if (std::find(bodyNodes.begin(), bodyNodes.end(), node) != bodyNodes.end()) {
						boneLine.start = engine::GetWorldPosition(node);
						break;
					}
				}

				boneLines.push_back(boneLine);
			}

			return boneLines;
		}

		float GetDistanceToLine(const Vector3& point, const BoneLine& line) {
			const Vector3 direction = line.end - line.start;
			const float lengthSquared = Dot(direction, direction);
			float along = 0.0f;

			if (lengthSquared > 0.0f) {
				along = std::clamp(Dot(point - line.start, direction) / lengthSquared, 0.0f, 1.0f);
			}

			return Length(point - (line.start + direction * along));
		}

		// Returns true if the bounding sphere of the weapon cannot touch any limb of the body it fell from, or the body is gone.
		bool IsClearOfBody(const Separation& separation, void* weapon3D) {
			void* actor = engine::LookupForm(separation.actorID);

			if (!actor || !engine::IsActor(actor) || !engine::Get3D(actor)) {
				return true;
			}

			Vector3 center;
			float radius = 0.0f;

			if (!engine::TryGetWorldBound(weapon3D, center, radius)) {
				return false;
			}

			const std::vector<BoneLine> boneLines = GetBoneLines(actor, separation.systemGroup);

			// Restoring the collision while the weapon overlaps a limb makes Havok push them apart with a force that tears the ragdoll's joints.
			return std::none_of(boneLines.begin(), boneLines.end(), [&](const BoneLine& boneLine) {
				return GetDistanceToLine(center, boneLine) < radius + kLimbReach;
			});
		}

		// Returns the direction from an actor away toward the dropped weapon, tilted up.
		Vector3 GetNudgeDirection(void* actor, void* droppedWeapon) {
			Vector3 away = engine::GetPosition(droppedWeapon) - engine::GetPosition(actor);
			away.z = 0.0f;
			away = Normalize(away) * (1.0f - kNudgeLift);
			away.z = kNudgeLift;

			return Normalize(away);
		}

		// Moves a body of the weapon into the ragdoll group, gives the body the hand velocity, and nudges the body.
		void ApplyToBody(Separation& separation, void* worldObject) {
			const std::uint32_t filterInfo = engine::GetFilterInfo(worldObject);
			separation.originalFilterInfo.push_back(filterInfo);

			if (separation.systemGroup) {
				engine::SetFilterInfo(worldObject, engine::WithSystemGroup(filterInfo, separation.systemGroup));
			}

			if (!engine::IsMobile(worldObject)) {
				return;
			}

			if (separation.handVelocity) {
				engine::SetVelocity(worldObject, *separation.handVelocity);
			}

			const float nudge = config::Get().grip.dropNudge;

			if (nudge > 0.0f) {
				engine::ApplyLinearImpulse(worldObject, separation.nudgeDirection * nudge);
			}
		}

		void LogApplied(const Separation& separation) {
			float handSpeed = -1.0f;

			if (separation.handVelocity) {
				handSpeed = Length(separation.handVelocity->linear);
			}

			SDG_LOG("Separation %08X: %zu bodies in group %u, hand speed %.2f, nudged (%.2f, %.2f, %.2f).", separation.weaponID, separation.originalFilterInfo.size(), separation.systemGroup, handSpeed, separation.nudgeDirection.x, separation.nudgeDirection.y, separation.nudgeDirection.z);
		}

		// Applies a separation to all bodies of the weapon.
		// Returns false while the weapon has no geometry.
		bool ApplySeparation(Separation& separation) {
			void* weapon3D = GetWeapon3D(separation);

			if (!weapon3D) {
				return false;
			}

			for (void* worldObject : engine::GetWorldObjects(weapon3D)) {
				ApplyToBody(separation, worldObject);
			}

			separation.applied = true;

			if (config::IsGripLoggingEnabled()) {
				LogApplied(separation);
			}

			return true;
		}

		// Writes back the original filter info of all bodies of the weapon.
		void RestoreCollision(const Separation& separation, void* weapon3D) {
			const std::vector<void*> worldObjects = engine::GetWorldObjects(weapon3D);

			// Rebuilt geometry has other bodies, stored filter info may no longer match.
			if (worldObjects.size() != separation.originalFilterInfo.size()) {
				return;
			}

			for (std::size_t index = 0; index < worldObjects.size(); ++index) {
				engine::SetFilterInfo(worldObjects[index], separation.originalFilterInfo[index]);
			}

			if (config::IsGripLoggingEnabled()) {
				SDG_LOG("Separation %08X: Restored after %.2f s.", separation.weaponID, separation.elapsed);
			}
		}

		// Advances a separation by the frame time.
		// Returns true when weapon-to-body separation is over.
		bool UpdateSeparation(Separation& separation, float secondsPassed) {
			separation.elapsed += secondsPassed;

			if (!separation.applied) {
				return !ApplySeparation(separation) && separation.elapsed >= kMaxWaitFor3D;
			}

			if (!separation.systemGroup) {
				return true;
			}

			// Collision between body and weapon stays off during separation to prevent spaghettification. 
			// Afterward timeout and nudge, collision is restored.
			if (separation.elapsed < config::Get().grip.separationTime) {
				return false;
			}

			// Unloaded weapon geometry loads with its original filter info.
			void* weapon3D = GetWeapon3D(separation);

			if (!weapon3D) {
				return true;
			}

			// A weapon at rest under or inside a limb stays separated until something moves the weapon away.
			if (!IsClearOfBody(separation, weapon3D)) {
				if (!separation.waitingForClearance && config::IsGripLoggingEnabled()) {
					SDG_LOG("Separation %08X: Touches the body after %.2f s, waiting.", separation.weaponID, separation.elapsed);
				}

				separation.waitingForClearance = true;

				return false;
			}

			RestoreCollision(separation, weapon3D);

			return true;
		}

	}

	// Returns the velocity of the ragdoll body that holds the weapon of an actor, usually the hand, or nothing.
	//
	// Thread: Main
	std::optional<engine::BodyVelocity> GetHandVelocity(void* actor) {
		void* node = engine::GetProjectileNode(actor);

		for (int depth = 0; node && depth < kMaxHandSearchDepth; ++depth, node = engine::GetParent(node)) {
			void* worldObject = engine::GetWorldObject(node);

			if (worldObject && engine::IsMobile(worldObject) && engine::IsBipedLayer(engine::GetFilterInfo(worldObject))) {
				return engine::GetVelocity(worldObject);
			}
		}

		return std::nullopt;
	}

	// Separates a dropped weapon from the body it fell from.
	//
	// Thread: Main
	void SeparateFromBody(void* actor, void* droppedWeapon, const std::optional<engine::BodyVelocity>& handVelocity) {
		const config::GripSettings& settings = config::Get().grip;

		if (!actor || !droppedWeapon) {
			return;
		}

		Separation separation;
		separation.weaponID = engine::GetFormID(droppedWeapon);
		separation.actorID = engine::GetFormID(actor);

		// The weapon joins the system group of the ragdoll.
		// Applied collision filter skips collisions inside a group.
		
		if (settings.separationTime > 0.0f) {
			separation.systemGroup = FindRagdollGroup(actor);
		}

		separation.nudgeDirection = GetNudgeDirection(actor, droppedWeapon);
		separation.handVelocity = handVelocity;

		if (!separation.systemGroup && config::IsGripLoggingEnabled()) {
			SDG_LOG("Separation %08X: No ragdoll group on actor %08X.", separation.weaponID, engine::GetFormID(actor));
		}

		ApplySeparation(separation);
		g_separations.push_back(std::move(separation));
	}

	// Advances all separations by game time of the last frame.
	//
	// Thread: Main
	void UpdateSeparations() {
		if (g_separations.empty()) {
			return;
		}

		const float secondsPassed = engine::GetSecondsPassed();

		std::erase_if(g_separations, [secondsPassed](Separation& separation) {
			return UpdateSeparation(separation, secondsPassed);
		});
	}

	// Clears all tracked separations.
	//
	// Thread: Main
	void ClearSeparations() {
		g_separations.clear();
	}

}
