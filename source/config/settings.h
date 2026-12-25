#pragma once

#include <string>

namespace sdg::config {

	// Grip
	
	struct GripSettings {
		// Toggles all grip functionality. 0 = vanilla
		bool enabled = true;

		// Always drop the equipped weapon on death (right away or after death gripping).
		// Overrides vanilla drop chance (`iDeathDropWeaponChance`) and performance limiters (`iMaxHiPerfCombatCount`).
		bool alwaysDrop = true;

		// Allows launchers to be death gripped and dropped.
		bool includeLaunchers = true;

		// Minimum duration to hold a weapon after death before being dropped, in seconds.
		float minDuration = 0.3f;

		// Maximum duration to hold a weapon after death before being dropped, in seconds.
		float maxDuration = 1.2f;

		// Time after the last shot fired for a weapon to be dropped, in seconds.
		float releaseDelay = 0.15f;

		// Time after dropping a weapon to disable collision between weapon and body, in seconds.
		// Fixes ragdolls going haywire if dropping a weapon "inside" of their bounds.
		// 0 = disabled/vanilla
		float separationTime = 0.5f;

		// Nudge added to weapon to push it away from body when dropped, in Havok units.
		// Increases probability for the weapon to actually clear the ragdoll bounds on drop.
		// 0 = disabled/vanilla
		float dropNudge = 15.0f;
	};

	// Discharge
	
	struct DischargeSettings {
		// Chance for an actor to death grip fire, global, 0-100%.
		float chance = 35.0f;

		// Chance for an actor killed in a killcam to death grip fire, 0-100%.
		float chanceInKillCam = 100.0f;

		// Chance for an actor killed in VATS to death grip fire, 0-100%.
		float chanceInVATS = 100.0f;

		// Minimum time after death to start firing when death gripping, in seconds.
		float minFirstShotDelay = 0.05f;

		// Maximum time after death to start firing when death gripping, in seconds.
		float maxFirstShotDelay = 0.35f;

		// Minimum number of rounds fired for fully automatic weapons when death gripping, in shots.
		int minBurst = 3;

		// Maximum number of rounds fired for fully automatic weapons when death gripping, in shots.
		int maxBurst = 10;

		// Added spread to weapons fired in death grip, in degrees.
		float extraSpread = 3.0f;
	};

	// Fixes
	
	struct FixSettings {
		// Force-drops weapons held by actors whose skeleton is lacking a weapon bone (e.g. super mutants).
		// In vanilla, super mutants mostly do not drop their equipped weapon on death.
		bool fixMissingWeaponNodes = true;
	};

	// Compatibility

	struct CompatibilitySettings {
		// Lowers condition of weapons dropped after a death grip like Famine does for loot.
		// Reads multiplier from Famine settings (`config\Famine.ini`), off without Famine.
		bool famineLootCondition = true;
	};

	// Loot Condition

	struct LootConditionSettings {
		// Lowers condition of weapons dropped after a death grip, as Famine does for loot.
		bool enabled = false;

		// Multiplier for condition of a dropped weapon, 0-1.
		float weaponMultiplier = 0.33f;
	};

	// Debug

	struct DebugSettings {
		// Enable logging for grips, drops, shots, releases.
		bool logGrips = false;

		// Enable logging for projectiles fired while death gripping.
		bool logShots = false;

		// Force fire all weapons on actor death, for debugging.
		bool forceDischarge = false;

		// Forces grip duration after death, in seconds, for debugging.
		float fixedDuration = 0.0f;
	};

	// Settings
	
	struct Settings {
		GripSettings grip;
		DischargeSettings discharge;
		FixSettings fixes;
		CompatibilitySettings compatibility;
		LootConditionSettings lootCondition;
		DebugSettings debug;
	};

	// Access

	void Load(const std::string& iniPath);

	void LoadFamine(const std::string& famineIniPath);

	const Settings& Get();

	// State

	inline bool IsGripLoggingEnabled() {
		return Get().debug.logGrips;
	}

}
