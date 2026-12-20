#include "grip/loot_condition.h"

#include "config/settings.h"
#include "engine/actors.h"
#include "engine/addresses.h"
#include "engine/forms.h"
#include "engine/weapons.h"
#include "utils/log.h"

namespace sdg::grip {

	// Lowers condition of a weapon dropped by an actor by Famine loot multiplier.
	//
	// Thread: Main
	void ApplyLootCondition(void* actor, void* droppedWeapon) {
		const config::LootConditionSettings& settings = config::Get().lootCondition;

		if (!settings.enabled || !droppedWeapon) {
			return;
		}

		// Same exceptions as Famine, companion gear and protected loot keep their condition.
		if (engine::IsPlayerTeammate(actor) || engine::HasNoAIAcquireFlag(actor)) {
			return;
		}

		void* weapon = engine::GetBaseForm(droppedWeapon);

		if (engine::GetFormType(weapon) != engine::kFormType_Weapon) {
			return;
		}

		// Same rule as Famine, a weapon at full condition was likely placed with intent and stays as is.
		const float condition = engine::GetHealth(droppedWeapon);

		if (condition < 0.0f || condition >= engine::GetBaseHealth(weapon)) {
			return;
		}

		const float lootCondition = condition * settings.weaponMultiplier;
		engine::SetHealth(droppedWeapon, lootCondition);

		if (config::IsGripLoggingEnabled()) {
			SDG_LOG("Drop %08X: Condition %.0f -> %.0f (Famine loot condition).", engine::GetFormID(droppedWeapon), condition, lootCondition);
		}
	}

}
