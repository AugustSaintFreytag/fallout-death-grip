#pragma once

namespace sdg::engine {

	bool HasMuzzleFlash(void* projectile);
	void ShowMuzzleFlash(void* source, void* projectile);

	void* GetMuzzleFlash(void* actor);
	bool IsMuzzleFlashOn(void* muzzleFlash);
	float GetMuzzleFlashClock(void* muzzleFlash);
	void SetMuzzleFlashClock(void* muzzleFlash, float seconds);
	void UpdateMuzzleFlash(void* muzzleFlash, float secondsPassed, void* source);

}
