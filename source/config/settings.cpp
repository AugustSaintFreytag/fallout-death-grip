#include "config/settings.h"

#include "utils/log.h"

#include <Windows.h>

#include <algorithm>
#include <cstdlib>
#include <utility>

namespace sdg::config {

	namespace {

		// Thread: Main
		Settings g_settings;

		bool ReadBool(const char* iniPath, const char* section, const char* key, bool fallbackValue) {
			return GetPrivateProfileIntA(section, key, static_cast<INT>(fallbackValue), iniPath) != 0;
		}

		float ReadFloat(const char* iniPath, const char* section, const char* key, float fallbackValue) {
			char valueText[32];
			GetPrivateProfileStringA(section, key, "", valueText, sizeof(valueText), iniPath);

			char* parseEnd = nullptr;
			const float parsedValue = std::strtof(valueText, &parseEnd);

			if (parseEnd == valueText) {
				return fallbackValue;
			}

			return parsedValue;
		}

		int ReadInt(const char* iniPath, const char* section, const char* key, int fallbackValue) {
			return static_cast<int>(GetPrivateProfileIntA(section, key, fallbackValue, iniPath));
		}

		float ReadPercent(const char* iniPath, const char* section, const char* key, float fallbackValue) {
			return std::clamp(ReadFloat(iniPath, section, key, fallbackValue), 0.0f, 100.0f);
		}

		float ReadSeconds(const char* iniPath, const char* section, const char* key, float fallbackValue) {
			return std::clamp(ReadFloat(iniPath, section, key, fallbackValue), 0.0f, 30.0f);
		}

		// Reads a seconds range from two keys and orders the range.
		void ReadSecondsRange(const char* iniPath, const char* section, const char* minimumKey, const char* maximumKey, float& minimum, float& maximum) {
			minimum = ReadSeconds(iniPath, section, minimumKey, minimum);
			maximum = ReadSeconds(iniPath, section, maximumKey, maximum);

			// A swapped pair still works.
			if (maximum < minimum) {
				std::swap(minimum, maximum);
			}
		}

		void LoadGrip(const char* iniPath, GripSettings& grip) {
			const char* section = "Grip";

			grip.enabled = ReadBool(iniPath, section, "bEnabled", grip.enabled);
			grip.alwaysDrop = ReadBool(iniPath, section, "bAlwaysDrop", grip.alwaysDrop);
			grip.includeLaunchers = ReadBool(iniPath, section, "bIncludeLaunchers", grip.includeLaunchers);
			ReadSecondsRange(iniPath, section, "fMinDuration", "fMaxDuration", grip.minDuration, grip.maxDuration);
			grip.releaseDelay = ReadSeconds(iniPath, section, "fReleaseDelay", grip.releaseDelay);
			grip.separationTime = ReadSeconds(iniPath, section, "fSeparationTime", grip.separationTime);
			grip.dropNudge = std::clamp(ReadFloat(iniPath, section, "fDropNudge", grip.dropNudge), 0.0f, 500.0f);
		}

		void LoadDischarge(const char* iniPath, DischargeSettings& discharge) {
			const char* section = "Discharge";

			discharge.chance = ReadPercent(iniPath, section, "fChance", discharge.chance);
			discharge.chanceInKillCam = ReadPercent(iniPath, section, "fChanceInKillCam", discharge.chanceInKillCam);
			discharge.chanceInVATS = ReadPercent(iniPath, section, "fChanceInVATS", discharge.chanceInVATS);
			ReadSecondsRange(iniPath, section, "fMinFirstShotDelay", "fMaxFirstShotDelay", discharge.minFirstShotDelay, discharge.maxFirstShotDelay);

			discharge.minBurst = std::clamp(ReadInt(iniPath, section, "iMinBurst", discharge.minBurst), 1, 60);
			discharge.maxBurst = std::clamp(ReadInt(iniPath, section, "iMaxBurst", discharge.maxBurst), 1, 60);

			if (discharge.maxBurst < discharge.minBurst) {
				std::swap(discharge.minBurst, discharge.maxBurst);
			}

			discharge.extraSpread = std::clamp(ReadFloat(iniPath, section, "fExtraSpread", discharge.extraSpread), 0.0f, 45.0f);
		}

		void LoadFixes(const char* iniPath, FixSettings& fixes) {
			fixes.fixMissingWeaponNodes = ReadBool(iniPath, "Fixes", "bFixMissingWeaponNodes", fixes.fixMissingWeaponNodes);
		}

		void LoadCompatibility(const char* iniPath, CompatibilitySettings& compatibility) {
			compatibility.famineLootCondition = ReadBool(iniPath, "Compatibility", "bFamineLootCondition", compatibility.famineLootCondition);
		}

		void LoadDebug(const char* iniPath, DebugSettings& debug) {
			const char* section = "Debug";

			debug.logGrips = ReadBool(iniPath, section, "bLogGrips", debug.logGrips);
			debug.logShots = ReadBool(iniPath, section, "bLogShots", debug.logShots);
			debug.forceDischarge = ReadBool(iniPath, section, "bForceDischarge", debug.forceDischarge);
			debug.fixedDuration = ReadSeconds(iniPath, section, "fFixedDuration", debug.fixedDuration);
		}

		void LogSettings(const Settings& settings) {
			const GripSettings& grip = settings.grip;
			const DischargeSettings& discharge = settings.discharge;
			const DebugSettings& debug = settings.debug;

			SDG_LOG("Config [Grip] bEnabled=%d bAlwaysDrop=%d bIncludeLaunchers=%d fMinDuration=%.2f fMaxDuration=%.2f fReleaseDelay=%.2f fSeparationTime=%.2f fDropNudge=%.1f", grip.enabled, grip.alwaysDrop, grip.includeLaunchers, grip.minDuration, grip.maxDuration, grip.releaseDelay, grip.separationTime, grip.dropNudge);
			SDG_LOG("Config [Discharge] fChance=%.1f fChanceInKillCam=%.1f fChanceInVATS=%.1f fMinFirstShotDelay=%.2f fMaxFirstShotDelay=%.2f iMinBurst=%d iMaxBurst=%d fExtraSpread=%.1f", discharge.chance, discharge.chanceInKillCam, discharge.chanceInVATS, discharge.minFirstShotDelay, discharge.maxFirstShotDelay, discharge.minBurst, discharge.maxBurst, discharge.extraSpread);
			SDG_LOG("Config [Fixes] bFixMissingWeaponNodes=%d", settings.fixes.fixMissingWeaponNodes);
			SDG_LOG("Config [Compatibility] bFamineLootCondition=%d", settings.compatibility.famineLootCondition);
			SDG_LOG("Config [Debug] bLogGrips=%d bLogShots=%d bForceDischarge=%d fFixedDuration=%.2f", debug.logGrips, debug.logShots, debug.forceDischarge, debug.fixedDuration);
		}

	}

	// Reads all settings from the INI at the given path. A missing key keeps the default.
	//
	// Thread: Main
	void Load(const std::string& iniPath) {
		const char* path = iniPath.c_str();

		LoadGrip(path, g_settings.grip);
		LoadDischarge(path, g_settings.discharge);
		LoadFixes(path, g_settings.fixes);
		LoadCompatibility(path, g_settings.compatibility);
		LoadDebug(path, g_settings.debug);

		SDG_LOG("Config loaded from '%s'.", path);
		LogSettings(g_settings);
	}

	// Reads loot condition settings from the Famine INI at the given path.
	//
	// Thread: Main
	void LoadFamine(const std::string& famineIniPath) {
		constexpr float kDefaultWeaponMultiplier = 0.33f;
		constexpr float kExtremeModeMultiplier = 0.25f;

		const char* path = famineIniPath.c_str();
		LootConditionSettings& lootCondition = g_settings.lootCondition;

		if (!g_settings.compatibility.famineLootCondition) {
			lootCondition.enabled = false;
			return;
		}

		// Without Famine, dropped weapons keep their condition.
		if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) {
			lootCondition.enabled = false;
			SDG_LOG("Config: No Famine INI at '%s', loot condition off.", path);

			return;
		}

		lootCondition.enabled = ReadBool(path, "GENERAL", "bLowConditionLoot", true);

		float weaponMultiplier = ReadFloat(path, "LOW CONDITION LOOT", "fWeaponConditionMultiplier", kDefaultWeaponMultiplier);

		// Famine falls back to the default for a value out of range.
		if (weaponMultiplier < 0.0f || weaponMultiplier > 1.0f) {
			weaponMultiplier = kDefaultWeaponMultiplier;
		}

		// Famine scales the multiplier down further for loot of a dying actor in extreme mode.
		if (ReadBool(path, "GENERAL", "bExtremeFamineMode", false)) {
			weaponMultiplier *= kExtremeModeMultiplier;
		}

		lootCondition.weaponMultiplier = weaponMultiplier;

		SDG_LOG("Config [Famine] bLowConditionLoot=%d weapon multiplier=%.3f", lootCondition.enabled, lootCondition.weaponMultiplier);
	}

	// Thread: Main
	const Settings& Get() {
		return g_settings;
	}

}
