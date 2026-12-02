#include "engine/actors.h"

#include "engine/addresses.h"
#include "engine/forms.h"
#include "utils/memory.h"

#include <cstdint>

namespace sdg::engine {

	using mem::Field;

	bool IsActor(void* reference) {
		const std::uint8_t formType = GetFormType(reference);

		return formType == kFormType_Character || formType == kFormType_Creature;
	}

	// Returns true for a dying or dead actor.
	bool IsDead(void* actor) {
		const auto lifeState = Field<std::uint32_t>(actor, kActor_LifeState);

		return lifeState == kLifeState_Dying || lifeState == kLifeState_Dead;
	}

	bool IsInCombat(void* actor) {
		using IsInCombatFn = bool(__thiscall*)(void* actor, bool notSearching);

		return mem::VirtualFunction<IsInCombatFn>(actor, kActorVtbl_IsInCombat)(actor, false);
	}

	void* GetProcess(void* actor) {
		return Field<void*>(actor, kActor_BaseProcess);
	}

	bool HasHighProcess(void* actor) {
		void* process = GetProcess(actor);

		return process && Field<std::uint32_t>(process, kProcess_Level) == 0;
	}

	// Returns the base form of the weapon an actor has equipped, or null.
	void* GetEquippedWeapon(void* actor) {
		using GetWeaponInfoFn = void*(__thiscall*)(void* process);

		void* process = GetProcess(actor);

		if (!process) {
			return nullptr;
		}

		void* weaponInfo = mem::VirtualFunction<GetWeaponInfoFn>(process, kProcessVtbl_GetWeaponInfo)(process);

		if (!weaponInfo) {
			return nullptr;
		}

		void* weapon = Field<void*>(weaponInfo, kEntry_Form);

		if (GetFormType(weapon) != kFormType_Weapon) {
			return nullptr;
		}

		return weapon;
	}

	bool IsWeaponOut(void* actor) {
		using IsWeaponOutFn = bool(__thiscall*)(void* actor);

		return reinterpret_cast<IsWeaponOutFn>(kActor_IsWeaponOut)(actor);
	}

	// Returns the root node of the loaded 3D of a reference, or null if not loaded.
	void* Get3D(void* reference) {
		using Get3DFn = void*(__thiscall*)(void* reference);

		return reinterpret_cast<Get3DFn>(kRefr_Get3D)(reference);
	}

	// Returns the node where projectiles spawn for an actor, or null.
	void* GetProjectileNode(void* actor) {
		using GetProjectileNodeFn = void*(__thiscall*)(void* actor);

		return mem::VirtualFunction<GetProjectileNodeFn>(actor, kActorVtbl_GetProjectileNode)(actor);
	}

	// Returns the node where the weapon of an actor drops, or null.
	void* GetWeaponNode(void* actor) {
		using GetBipedAnimFn = void*(__thiscall*)(void* actor);
		using GetWeaponNodeFn = void*(__thiscall*)(void* process, void* bipedAnim);

		void* process = GetProcess(actor);

		if (!process) {
			return nullptr;
		}

		// The process asks with the biped of the actor, like the engine does.
		void* bipedAnim = mem::VirtualFunction<GetBipedAnimFn>(actor, kActorVtbl_GetBipedAnim)(actor);

		return mem::VirtualFunction<GetWeaponNodeFn>(process, kProcessVtbl_GetWeaponNode)(process, bipedAnim);
	}

	// Returns the weapon node field of a middle high or high process, or null for lower processes.
	void* GetProcessWeaponNode(void* process) {
		if (!process || Field<std::uint32_t>(process, kProcess_Level) > kProcessLevel_MiddleHigh) {
			return nullptr;
		}

		return Field<void*>(process, kMiddleHighProcess_WeaponNode);
	}

	// Returns the projectile node field of a middle high or high process, or null for lower processes.
	void* GetProcessProjectileNode(void* process) {
		if (!process || Field<std::uint32_t>(process, kProcess_Level) > kProcessLevel_MiddleHigh) {
			return nullptr;
		}

		return Field<void*>(process, kMiddleHighProcess_ProjectileNode);
	}

}
