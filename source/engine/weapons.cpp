#include "engine/weapons.h"

#include "engine/addresses.h"
#include "utils/memory.h"

#include <algorithm>

namespace sdg::engine {

	using mem::Field;

	std::uint8_t GetWeaponType(void* weapon) {
		return Field<std::uint8_t>(weapon, kWeapon_Type);
	}

	bool IsAutomatic(void* weapon) {
		return (Field<std::uint8_t>(weapon, kWeapon_Flags1) & kWeaponFlag1_Automatic) != 0;
	}

	// Returns true for a weapon built into the wielder, like a robot's gun.
	bool IsEmbedded(void* weapon) {
		return (Field<std::uint8_t>(weapon, kWeapon_Flags1) & kWeaponFlag1_Embedded) != 0;
	}

	// Returns true for a weapon with the Can't Drop flag.
	bool IsUndroppable(void* weapon) {
		return (Field<std::uint8_t>(weapon, kWeapon_Flags1) & kWeaponFlag1_CantDrop) != 0;
	}

	bool HasProjectile(void* weapon) {
		return Field<void*>(weapon, kWeapon_Projectile) != nullptr;
	}

	// Returns true for a weapon that fires projectiles from the hand: pistols, rifles, automatics, energy, and handle weapons.
	// Launchers count only if included.
	bool IsFirearm(void* weapon, bool includeLaunchers) {
		std::uint8_t lastFirearmType = kWeaponType_TwoHandLauncher - 1;

		if (includeLaunchers) {
			lastFirearmType = kWeaponType_TwoHandLauncher;
		}

		const std::uint8_t weaponType = GetWeaponType(weapon);

		return weaponType >= kWeaponType_OneHandPistol && weaponType <= lastFirearmType && HasProjectile(weapon);
	}

	// Returns the full condition of a weapon in health points.
	float GetBaseHealth(void* weapon) {
		return static_cast<float>(Field<std::uint32_t>(weapon, kWeapon_BaseHealth));
	}

	// Returns the fire rate of a weapon in shots per second.
	float GetFireRate(void* weapon) {
		return Field<float>(weapon, kWeapon_FireRate);
	}

	// Returns the full spread of a weapon in degrees, minimum spread included.
	float GetSpread(void* weapon) {
		return std::max(0.0f, Field<float>(weapon, kWeapon_MinSpread) + Field<float>(weapon, kWeapon_Spread));
	}

}
