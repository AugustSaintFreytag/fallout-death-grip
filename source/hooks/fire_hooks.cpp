#include "hooks/fire_hooks.h"

#include "debug/shot_probe.h"
#include "engine/actors.h"
#include "engine/addresses.h"
#include "engine/muzzle_flash.h"
#include "utils/log.h"
#include "utils/memory.h"

#include <cstdint>

namespace sdg::hooks {

	using mem::Field;

	namespace {

		using SpawnProjectileFn = void*(__cdecl*)(void* projectile, void* source, void* combatController, void* weapon, Vector3 position, float rotationZ, float rotationX, void* argument8, void* liveGrenadeTarget, std::uint32_t alwaysHit, std::uint32_t ignoreGravity, float angularMomentumZ, float angularMomentumX, void* cell);

		// State of the shot in progress.
		struct ShotInProgress {
			void* actor = nullptr;
			const grip::BarrelAim* barrelAim = nullptr;
			int numberOfProjectiles = 0;
		};

		// Previous target of the spawn call, which can be a hook of another plugin.
		SpawnProjectileFn g_spawnProjectile = nullptr;

		// Thread: Main
		ShotInProgress g_shotInProgress;

		// Spawns the projectile of each pellet, aligned with the barrel for gripped shots.
		void* __cdecl Hook_SpawnProjectile(void* projectile, void* source, void* combatController, void* weapon, Vector3 position, float rotationZ, float rotationX, void* argument8, void* liveGrenadeTarget, std::uint32_t alwaysHit, std::uint32_t ignoreGravity, float angularMomentumZ, float angularMomentumX, void* cell) {
			const bool isGripShot = g_shotInProgress.actor && source == g_shotInProgress.actor;

			if (isGripShot && g_shotInProgress.barrelAim) {
				const grip::ProjectileAngles angles = grip::ScatterShot(*g_shotInProgress.barrelAim);

				position = g_shotInProgress.barrelAim->position;
				rotationZ = angles.rotationZ;
				rotationX = angles.rotationX;
			}

			void* spawned = g_spawnProjectile(projectile, source, combatController, weapon, position, rotationZ, rotationX, argument8, liveGrenadeTarget, alwaysHit, ignoreGravity, angularMomentumZ, angularMomentumX, cell);

			if (isGripShot) {
				// Engine presents no muzzle flash for a dead source.
				if (spawned && engine::HasMuzzleFlash(spawned)) {
					engine::ShowMuzzleFlash(source, spawned);
				}

				++g_shotInProgress.numberOfProjectiles;
				debug::TrackShot(spawned, position, grip::DirectionFromAngles({rotationZ, rotationX}));
			}

			return spawned;
		}

	}

	// Installs the hook of the projectile spawn.
	// Returns false if the call site does not hold a call.
	//
	// Thread: Main
	bool InstallFireHooks() {
		const std::uintptr_t previousTarget = mem::RedirectCall(engine::kFire_SpawnProjectileCall, reinterpret_cast<void*>(&Hook_SpawnProjectile));

		if (!previousTarget) {
			SDG_LOG("Error: Projectile spawn call at %08X is not a call.", static_cast<unsigned>(engine::kFire_SpawnProjectileCall));
			return false;
		}

		g_spawnProjectile = reinterpret_cast<SpawnProjectileFn>(previousTarget);

		SDG_LOG("Hooks: TESObjectWEAP::Fire projectile spawn %08X -> %p (previous %08X, chained to another plugin %d)", static_cast<unsigned>(engine::kFire_SpawnProjectileCall), &Hook_SpawnProjectile, static_cast<unsigned>(previousTarget), previousTarget != engine::kProjectile_Spawn);
		return true;
	}

	// Fires the given weapon once from the hand of an actor.
	// Returns the number of projectiles spawned, or 0 when not a high process.
	//
	// Thread: Main
	int FireWeapon(void* actor, void* weapon, const grip::BarrelAim* barrelAim) {
		using FireFn = void(__thiscall*)(void* weapon, void* source);

		if (!engine::HasHighProcess(actor)) {
			return 0;
		}

		void* process = engine::GetProcess(actor);
		auto& weaponInfo = Field<void*>(process, engine::kHighProcess_WeaponInfo);
		auto& ammoInfo = Field<void*>(process, engine::kHighProcess_AmmoInfo);

		// Clearing the weapon and ammo entries keeps the engine from using ammo, like JIP FireWeaponEx.
		
		void* savedWeaponInfo = weaponInfo;
		void* savedAmmoInfo = ammoInfo;
		weaponInfo = nullptr;
		ammoInfo = nullptr;

		g_shotInProgress = {actor, barrelAim, 0};
		reinterpret_cast<FireFn>(engine::kWeapon_Fire)(weapon, actor);
		const int numberOfProjectiles = g_shotInProgress.numberOfProjectiles;
		g_shotInProgress = {};

		weaponInfo = savedWeaponInfo;
		ammoInfo = savedAmmoInfo;

		return numberOfProjectiles;
	}

}
