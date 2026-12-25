#include "grip/grips.h"

#include "config/settings.h"
#include "debug/drop_probe.h"
#include "engine/actors.h"
#include "engine/forms.h"
#include "engine/game_time.h"
#include "engine/scene.h"
#include "engine/weapons.h"
#include "grip/barrel_aim.h"
#include "grip/discharge.h"
#include "grip/loot_condition.h"
#include "grip/muzzle_flashes.h"
#include "grip/separation.h"
#include "hooks/drop_hooks.h"
#include "hooks/fire_hooks.h"
#include "utils/log.h"
#include "utils/random.h"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <vector>

namespace sdg::grip {

	namespace {

		struct Grip {
			std::uint32_t actorId = 0;
			void* weapon = nullptr;
			float elapsed = 0.0f;
			float holdDuration = 0.0f;
			Discharge discharge;
			int numberOfShotsFired = 0;
			float lastShotTime = 0.0f;
			const char* endReason = "";
		};

		// Outcome of a grip update.
		enum class GripState {
			Holding,
			Release,
			Lost
		};

		// Thread: Main
		std::vector<Grip> g_grips;

		bool IsGripping(std::uint32_t actorID) {
			return std::any_of(g_grips.begin(), g_grips.end(), [actorID](const Grip& grip) { return grip.actorId == actorID; });
		}

		float RollHoldDuration() {
			const config::Settings& settings = config::Get();

			if (settings.debug.fixedDuration > 0.0f) {
				return settings.debug.fixedDuration;
			}

			return random::Range(settings.grip.minDuration, settings.grip.maxDuration);
		}

		// Returns true if the weapon of a dying actor qualifies for a grip.
		bool IsGrippableWeapon(void* actor, void* weapon) {
			if (!weapon || !engine::IsWeaponOut(actor) || engine::IsEmbedded(weapon)) {
				return false;
			}

			return engine::IsFirearm(weapon, config::Get().grip.includeLaunchers);
		}

		Grip CreateGrip(void* actor, void* weapon, DischargeSituation situation) {
			Grip grip;
			grip.actorId = engine::GetFormID(actor);
			grip.weapon = weapon;
			grip.holdDuration = RollHoldDuration();
			grip.discharge = PlanDischarge(weapon, situation);

			if (config::IsGripLoggingEnabled()) {
				SDG_LOG("Death %08X: Grip on weapon %08X for %.2f s, %d shots from %.2f s every %.3f s (automatic %d, fire rate %.2f, %s).", grip.actorId, engine::GetFormID(weapon), grip.holdDuration, grip.discharge.numberOfShots, grip.discharge.firstShotTime, grip.discharge.interval, engine::IsAutomatic(weapon), engine::GetFireRate(weapon), grip.discharge.decision);
			}

			return grip;
		}

		// Fires the next planned shot of a grip.
		void FireShot(Grip& grip, void* actor) {
			// Without a projectile node, engine aims by the actor's heading and pitch 
			// but we want shots to follow actual weapon/barrel alignment.

			BarrelAim barrelAim;			
			const bool aimsAlongBarrel = TryGetBarrelAim(actor, grip.weapon, barrelAim);

			const BarrelAim* shotAim = nullptr;

			if (aimsAlongBarrel) {
				shotAim = &barrelAim;
			}

			// Cooldown from a shot fired just before death would swallow first muzzle flash.
			// Later shots of a burst keep engine pacing, fast guns flash every other round.
			if (grip.numberOfShotsFired == 0) {
				ReadyMuzzleFlash(actor);
			}

			const int numberOfProjectiles = hooks::FireWeapon(actor, grip.weapon, shotAim);
			const bool showsMuzzleFlash = TrackMuzzleFlash(actor);

			++grip.numberOfShotsFired;
			grip.lastShotTime = grip.elapsed;

			if (config::IsGripLoggingEnabled()) {
				SDG_LOG("Grip %08X: Shot %d/%d at %.2f s, %d projectiles, along barrel %d, muzzle flash %d.", grip.actorId, grip.numberOfShotsFired, grip.discharge.numberOfShots, grip.elapsed, numberOfProjectiles, aimsAlongBarrel, showsMuzzleFlash);
			}
		}

		bool IsShotDue(const Grip& grip) {
			const Discharge& discharge = grip.discharge;

			if (grip.numberOfShotsFired >= discharge.numberOfShots) {
				return false;
			}

			return grip.elapsed >= discharge.firstShotTime + discharge.interval * static_cast<float>(grip.numberOfShotsFired);
		}

		bool IsFinished(const Grip& grip) {
			const float releaseDelay = config::Get().grip.releaseDelay;

			if (grip.numberOfShotsFired < grip.discharge.numberOfShots || grip.elapsed < grip.holdDuration) {
				return false;
			}

			// A discharge holds the grip until release delay after final shot.
			return grip.numberOfShotsFired == 0 || grip.elapsed >= grip.lastShotTime + releaseDelay;
		}

		GripState EndGrip(Grip& grip, GripState state, const char* reason) {
			grip.endReason = reason;

			return state;
		}

		// Advances a grip by the given frame time and fires a shot when due, max. one shot per frame.
		// Returns whether the grip is held, drops the weapon, or is lost.
		GripState UpdateGrip(Grip& grip, float secondsPassed) {
			void* actor = engine::LookupForm(grip.actorId);

			if (!actor || !engine::IsActor(actor)) {
				return EndGrip(grip, GripState::Lost, "actor gone");
			}

			if (!engine::IsDead(actor)) {
				return EndGrip(grip, GripState::Lost, "actor alive");
			}

			if (!engine::Get3D(actor)) {
				return EndGrip(grip, GripState::Lost, "3D unloaded");
			}

			// Assume another site dropped the weapon (e.g. crippled arms).
			if (engine::GetEquippedWeapon(actor) != grip.weapon) {
				return EndGrip(grip, GripState::Lost, "weapon unequipped");
			}

			// Check whether weapon or arm holding weapon has been lost.

			void* projectileNode = engine::GetProjectileNode(actor);

			if (!projectileNode || !engine::HasParent(projectileNode)) {
				return EndGrip(grip, GripState::Release, "weapon model detached");
			}

			grip.elapsed += secondsPassed;

			if (IsShotDue(grip)) {
				FireShot(grip, actor);
			}

			if (IsFinished(grip)) {
				return EndGrip(grip, GripState::Release, "finished");
			}

			return GripState::Holding;
		}

		// Drops the weapon of a grip and separates the dropped weapon from the body.
		void ReleaseGrip(const Grip& grip, void* actor, const char* reason) {
			const bool logGrips = config::IsGripLoggingEnabled();

			if (logGrips) {
				SDG_LOG("Grip %08X: Released after %.2f s (%s), %d shots.", grip.actorId, grip.elapsed, reason, grip.numberOfShotsFired);
				debug::LogDropBlockers(actor, grip.weapon);
			}

			// The hand velocity must be read before dropping while weapon model is still connected to hand.
			const std::optional<engine::BodyVelocity> handVelocity = GetHandVelocity(actor);
			void* droppedWeapon = hooks::DropGrippedWeapon(actor);
			ApplyLootCondition(actor, droppedWeapon);
			SeparateFromBody(actor, droppedWeapon, handVelocity);

			if (logGrips) {
				debug::LogDropResult(actor, grip.weapon);
			}
		}

	}

	// Begins a grip on the weapon of a dying actor.
	// Returns false if the weapon drops at once.
	//
	// Thread: Main
	bool TryBeginGrip(void* actor) {
		if (!engine::IsActor(actor) || actor == engine::GetPlayer() || !engine::Get3D(actor)) {
			return false;
		}

		void* weapon = engine::GetEquippedWeapon(actor);

		if (!IsGrippableWeapon(actor, weapon)) {
			if (config::IsGripLoggingEnabled()) {
				SDG_LOG("Death %08X: Dropped at once (weapon %08X).", engine::GetFormID(actor), engine::GetFormID(weapon));
			}

			return false;
		}

		if (IsGripping(engine::GetFormID(actor))) {
			return true;
		}

		DischargeSituation situation = DischargeSituation::Standard;

		if (engine::IsInVATSPlayback()) {
			situation = DischargeSituation::VATS;
		}

		g_grips.push_back(CreateGrip(actor, weapon, situation));

		return true;
	}

	// Plans the shots of the grip of an actor again for a situation, replacing the previous plan.
	// Does nothing without a grip, or after the first shot.
	//
	// Thread: Main
	void ReplanDischarge(void* actor, DischargeSituation situation) {
		const std::uint32_t actorId = engine::GetFormID(actor);

		const auto found = std::find_if(g_grips.begin(), g_grips.end(), [actorId](const Grip& grip) { return grip.actorId == actorId; });

		if (found == g_grips.end() || found->numberOfShotsFired > 0) {
			return;
		}

		found->discharge = PlanDischarge(found->weapon, situation);

		if (config::IsGripLoggingEnabled()) {
			SDG_LOG("Grip %08X: Discharge planned again, %d shots from %.2f s every %.3f s (%s).", found->actorId, found->discharge.numberOfShots, found->discharge.firstShotTime, found->discharge.interval, found->discharge.decision);
		}
	}

	// Advances all grips by the game time of the last frame.
	//
	// Thread: Main
	void UpdateGrips() {
		if (g_grips.empty()) {
			return;
		}

		const float secondsPassed = engine::GetSecondsPassed();

		// Release can kill or drop other actors, wait for next frame.

		std::vector<Grip> grips;
		grips.swap(g_grips);

		for (Grip& grip : grips) {
			switch (UpdateGrip(grip, secondsPassed)) {
			case GripState::Holding:
				g_grips.push_back(grip);
				break;

			case GripState::Release:
				ReleaseGrip(grip, engine::LookupForm(grip.actorId), grip.endReason);
				break;

			case GripState::Lost:
				if (config::IsGripLoggingEnabled()) {
					SDG_LOG("Grip %08X: Lost after %.2f s (%s).", grip.actorId, grip.elapsed, grip.endReason);
				}

				break;
			}
		}
	}

	// Drops the weapons of all grips at once.
	//
	// Thread: Main
	void ReleaseAllGrips() {
		std::vector<Grip> grips;
		grips.swap(g_grips);

		for (const Grip& grip : grips) {
			void* actor = engine::LookupForm(grip.actorId);

			if (actor && engine::IsActor(actor) && engine::GetEquippedWeapon(actor) == grip.weapon) {
				ReleaseGrip(grip, actor, "save");
			}
		}
	}

	// Clears all tracked grips.
	//
	// Thread: Main
	void ClearGrips() {
		g_grips.clear();
	}

}
