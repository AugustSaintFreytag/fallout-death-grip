#pragma once

#include <cstdint>

namespace sdg::engine {

	std::uint8_t GetWeaponType(void* weapon);
	bool IsAutomatic(void* weapon);
	bool IsEmbedded(void* weapon);
	bool IsUndroppable(void* weapon);
	bool HasProjectile(void* weapon);
	bool IsFirearm(void* weapon, bool includeLaunchers);

	float GetBaseHealth(void* weapon);
	float GetFireRate(void* weapon);
	float GetSpread(void* weapon);

}
