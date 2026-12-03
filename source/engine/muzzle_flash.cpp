#include "engine/muzzle_flash.h"

#include "engine/actors.h"
#include "engine/addresses.h"
#include "engine/forms.h"
#include "utils/memory.h"

#include <cstdint>

namespace sdg::engine {

	using mem::Field;

	// Returns true if a projectile reference shows a muzzle flash.
	bool HasMuzzleFlash(void* projectile) {
		void* base = GetBaseForm(projectile);

		// Same test as the engine (EXE 0x9C2FF0): flag set and a model path present.
		if (!base || !(Field<std::uint16_t>(base, kProjectileBase_Flags) & kProjectileFlag_MuzzleFlash)) {
			return false;
		}

		const char* modelPath = Field<const char*>(base, kProjectileBase_MuzzleFlashModelPath);

		return modelPath && modelPath[0];
	}

	// Shows the muzzle flash of a projectile at the projectile node of a source.
	//
	// Thread: Main
	void ShowMuzzleFlash(void* source, void* projectile) {
		using ShowMuzzleFlashFn = void(__cdecl*)(void* source, void* projectile);

		reinterpret_cast<ShowMuzzleFlashFn>(kShowMuzzleFlash)(source, projectile);
	}

	// Returns the muzzle flash of the high process of an actor, or null.
	void* GetMuzzleFlash(void* actor) {
		using GetMuzzleFlashFn = void*(__thiscall*)(void* process);

		if (!HasHighProcess(actor)) {
			return nullptr;
		}

		void* process = GetProcess(actor);

		return mem::VirtualFunction<GetMuzzleFlashFn>(process, kHighProcessVtbl_GetMuzzleFlash)(process);
	}

	bool IsMuzzleFlashOn(void* muzzleFlash) {
		return Field<std::uint8_t>(muzzleFlash, kMuzzleFlash_Enabled) != 0;
	}

	// Returns the countdown timer of a muzzle flash.
	float GetMuzzleFlashClock(void* muzzleFlash) {
		return Field<float>(muzzleFlash, kMuzzleFlash_Clock);
	}

	// Sets the countdown timer of a muzzle flash.
	void SetMuzzleFlashClock(void* muzzleFlash, float seconds) {
		// Engine sets timer to 0.1 s after a flash ends. MuzzleFlash::Enable (EXE 0x9BB690) ignores shots until timer reaches 0.
		Field<float>(muzzleFlash, kMuzzleFlash_Clock) = seconds;
	}

	// Advances a muzzle flash by the given game seconds.
	//
	// Thread: Main
	void UpdateMuzzleFlash(void* muzzleFlash, float secondsPassed, void* source) {
		using UpdateMuzzleFlashFn = void(__thiscall*)(void* muzzleFlash, float secondsPassed, void* source);

		reinterpret_cast<UpdateMuzzleFlashFn>(kMuzzleFlash_Update)(muzzleFlash, secondsPassed, source);
	}

}
