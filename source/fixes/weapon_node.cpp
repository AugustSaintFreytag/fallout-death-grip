#include "fixes/weapon_node.h"

#include "config/settings.h"
#include "engine/actors.h"
#include "engine/addresses.h"
#include "engine/scene.h"
#include "utils/log.h"
#include "utils/memory.h"

#include <cstdint>
#include <iterator>

namespace sdg::fixes {

	namespace {

		using GetWeaponNodeFn = void*(__thiscall*)(void* process, void* bipedAnim);

		// Returns the node a weapon model hangs from, or null.
		void* GetWeaponModelNode(void* process) {
			void* projectileNode = engine::GetProcessProjectileNode(process);

			if (!projectileNode) {
				return nullptr;
			}

			// The model hangs below the parent of the projectile node. Without a parent, the projectile node serves.
			void* parent = engine::GetParent(projectileNode);

			if (!parent) {
				return projectileNode;
			}

			return parent;
		}

		// Returns the weapon node of the engine, or a fallback node if the biped has none.
		void* __fastcall Hook_TryDropGetWeaponNode(void* process, void*, void* bipedAnim) {
			void* weaponNode = mem::VirtualFunction<GetWeaponNodeFn>(process, engine::kProcessVtbl_GetWeaponNode)(process, bipedAnim);

			if (weaponNode) {
				return weaponNode;
			}

			// Super mutants lack the weapon bone of the biped and keep their weapon without the fallback.
			const char* fallbackName = "process weapon node";
			weaponNode = engine::GetProcessWeaponNode(process);

			if (!weaponNode) {
				fallbackName = "weapon model";
				weaponNode = GetWeaponModelNode(process);
			}

			if (!weaponNode) {
				fallbackName = "none";
			}

			if (config::IsGripLoggingEnabled()) {
				SDG_LOG("Fix: Drop of process %p has no biped weapon node, %s %p used.", process, fallbackName, weaponNode);
			}

			return weaponNode;
		}

	}

	// Installs a fallback weapon node for the weapon drop.
	// Returns false if the patch site does not hold the expected code.
	//
	// Thread: Main
	bool InstallWeaponNodeFix() {
		// mov eax, [edx+0x190] / call eax
		constexpr std::uint8_t kExpectedBytes[] = {0x8B, 0x82, 0x90, 0x01, 0x00, 0x00, 0xFF, 0xD0};

		if (!config::Get().fixes.fixMissingWeaponNodes) {
			return true;
		}

		if (!mem::ReplaceWithCall(engine::kTryDrop_GetWeaponNodeCall, kExpectedBytes, std::size(kExpectedBytes), reinterpret_cast<void*>(&Hook_TryDropGetWeaponNode))) {
			SDG_LOG("Error: Weapon node call at %08X is not the expected code. Another loaded plugin may have patched it.", static_cast<unsigned>(engine::kTryDrop_GetWeaponNodeCall));

			return false;
		}

		SDG_LOG("Hooks: Actor::TryDropWeapon weapon node call at %08X -> %p", static_cast<unsigned>(engine::kTryDrop_GetWeaponNodeCall), &Hook_TryDropGetWeaponNode);

		return true;
	}

}
