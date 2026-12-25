#include "hooks/drop_hooks.h"

#include "config/settings.h"
#include "engine/addresses.h"
#include "engine/game_time.h"
#include "grip/grips.h"
#include "utils/log.h"
#include "utils/memory.h"
#include "utils/threads.h"

#include <cstdint>
#include <utility>

namespace sdg::hooks {

	namespace {

		using TryDropWeaponFn = void(__thiscall*)(void* actor);
		using IsWeaponOutFn = bool(__thiscall*)(void* actor);
		using AddDroppedItemFn = void(__cdecl*)(void* actor, void* droppedRef);
		using SetSlowMotionCameraFn = void(__thiscall*)(void* player, void* target, float seconds, int isKillShot, int limb);

		// Previous call targets of the redirected calls.
		TryDropWeaponFn g_tryDropWeapon = nullptr;
		IsWeaponOutFn g_isWeaponOut = nullptr;
		AddDroppedItemFn g_addDroppedItem = nullptr;
		SetSlowMotionCameraFn g_setSlowMotionCamera = nullptr;

		// Actor whose gripped weapon is being dropped.
		//
		// Thread: Main
		void* g_grippedActor = nullptr;

		// Weapon reference created by the drop of the gripped weapon.
		//
		// Thread: Main
		void* g_droppedWeapon = nullptr;

		// Reports the weapon as out for the actor of a gripped weapon drop.
		bool __fastcall Hook_TryDropIsWeaponOut(void* actor) {
			// The weapon was drawn when the grip began, even if the engine reports the weapon as holstered by now.
			if (actor == g_grippedActor) {
				return true;
			}

			return g_isWeaponOut(actor);
		}

		// Remembers the dropped reference of a gripped weapon drop.
		void __cdecl Hook_TryDropAddDroppedItem(void* actor, void* droppedRef) {
			g_addDroppedItem(actor, droppedRef);

			if (actor == g_grippedActor) {
				g_droppedWeapon = droppedRef;
			}
		}

		// Plans the discharge of the killed actor again if the kill started the slow motion camera.
		void __fastcall Hook_KillSetSlowMotionCamera(void* player, void*, void* target, float seconds, int isKillShot, int limb) {
			const float timerBefore = engine::GetSlowMotionTimer();

			g_setSlowMotionCamera(player, target, seconds, isKillShot, limb);

			// If the timer started running, the engine did not bail out (setting off, cooldown, VATS).
			if (threads::IsMainThread() && timerBefore <= 0.0f && engine::GetSlowMotionTimer() > 0.0f) {
				grip::ReplanDischarge(target, grip::DischargeSituation::KillCam);
			}
		}

		// Redirects a call and stores the previous target.
		template <typename Function>
		bool RedirectCallChained(std::uintptr_t callAddress, void* hookFunction, std::uintptr_t vanillaTarget, Function& previousFunction, const char* callName) {
			const std::uintptr_t previousTarget = mem::RedirectCall(callAddress, hookFunction);

			if (!previousTarget) {
				SDG_LOG("Error: %s at %08X is not a call.", callName, static_cast<unsigned>(callAddress));

				return false;
			}

			previousFunction = reinterpret_cast<Function>(previousTarget);

			SDG_LOG("Hooks: %s %08X -> %p (previous %08X, chained to another plugin %d)", callName, static_cast<unsigned>(callAddress), hookFunction, static_cast<unsigned>(previousTarget), previousTarget != vanillaTarget);

			return true;
		}

		// Begins a grip on the weapon of a dying actor, or drops the weapon at once.
		void __fastcall Hook_KillTryDropWeapon(void* actor) {
			if (threads::IsMainThread() && grip::TryBeginGrip(actor)) {
				return;
			}

			DropWeapon(actor);
		}

		// Turns a conditional jump into an unconditional jump.
		bool ForceUnconditionalJump(std::uintptr_t address, std::uint8_t conditionalOpcode, const char* jumpName) {
			constexpr std::uint8_t kJumpOpcode = 0xEB;

			const std::uint8_t expectedBytes[] = {conditionalOpcode};
			const std::uint8_t replacementBytes[] = {kJumpOpcode};

			// Check if another plugin has patched the site already, run along.
			if (*reinterpret_cast<const std::uint8_t*>(address) == kJumpOpcode) {
				SDG_LOG("Hooks: Actor::Kill %s skip at %08X was already removed by another plugin", jumpName, static_cast<unsigned>(address));
				return true;
			}

			if (!mem::PatchBytes(address, expectedBytes, replacementBytes, 1)) {
				SDG_LOG("Error: Actor::Kill %s skip at %08X is not the expected jump. Another loaded plugin may have patched it.", jumpName, static_cast<unsigned>(address));
				return false;
			}

			SDG_LOG("Hooks: Actor::Kill %s skip at %08X removed", jumpName, static_cast<unsigned>(address));
			return true;
		}

	}

	// Installs the hooks of the death drop.
	// Returns false on byte mismatch.
	//
	// Thread: Main
	bool InstallDropHooks() {
		constexpr std::uint8_t kJbeOpcode = 0x76;
		constexpr std::uint8_t kJbOpcode = 0x72;

		const config::GripSettings& settings = config::Get().grip;

		if (!settings.enabled) {
			return true;
		}

		if (!RedirectCallChained(engine::kKill_TryDropWeaponCall, reinterpret_cast<void*>(&Hook_KillTryDropWeapon), engine::kActor_TryDropWeapon, g_tryDropWeapon, "Actor::Kill death drop")) {
			return false;
		}

		// Grips work without these hooks. Then a weapon reported as holstered stays with the body, and a dropped weapon without a reference jerks the ragdoll.
		bool installed = RedirectCallChained(engine::kTryDrop_IsWeaponOutCall, reinterpret_cast<void*>(&Hook_TryDropIsWeaponOut), engine::kActor_IsWeaponOut, g_isWeaponOut, "Actor::TryDropWeapon weapon out check");

		installed &= RedirectCallChained(engine::kTryDrop_AddDroppedItemCall, reinterpret_cast<void*>(&Hook_TryDropAddDroppedItem), engine::kActor_AddDroppedItem, g_addDroppedItem, "Actor::TryDropWeapon dropped item");

		installed &= RedirectCallChained(engine::kKill_SlowMotionCameraCall, reinterpret_cast<void*>(&Hook_KillSetSlowMotionCamera), engine::kPlayer_SetSlowMotionCamera, g_setSlowMotionCamera, "Actor::Kill slow motion camera");

		if (!settings.alwaysDrop) {
			return installed;
		}

		installed &= ForceUnconditionalJump(engine::kKill_NumberOfCombatantsJump, kJbeOpcode, "combat count");
		installed &= ForceUnconditionalJump(engine::kKill_DropChanceJump, kJbOpcode, "drop chance");

		return installed;
	}

	// Drops the gripped weapon of an actor.
	// Returns the dropped weapon reference, or null if the engine kept the weapon.
	//
	// Thread: Main
	void* DropGrippedWeapon(void* actor) {
		g_grippedActor = actor;
		g_droppedWeapon = nullptr;

		DropWeapon(actor);

		g_grippedActor = nullptr;

		return std::exchange(g_droppedWeapon, nullptr);
	}

	// Drops the equipped weapon of an actor.
	//
	// Thread: Main
	void DropWeapon(void* actor) {
		TryDropWeaponFn tryDropWeapon = g_tryDropWeapon;

		// A hook of another plugin that redirected the call first stays in the chain.
		if (!tryDropWeapon) {
			tryDropWeapon = reinterpret_cast<TryDropWeaponFn>(engine::kActor_TryDropWeapon);
		}

		tryDropWeapon(actor);
	}

}
