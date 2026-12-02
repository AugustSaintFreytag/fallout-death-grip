#include "debug/drop_probe.h"

#include "engine/actors.h"
#include "engine/forms.h"
#include "engine/weapons.h"
#include "utils/log.h"

namespace sdg::debug {

	// Logs the conditions that keep the engine from dropping a weapon.
	//
	// Thread: Main
	void LogDropBlockers(void* actor, void* weapon) {
		void* process = engine::GetProcess(actor);
		SDG_LOG("Drop %08X: Weapon %08X out %d, CantDrop %d, embedded %d, high process %d, weapon node %p (process field %p, projectile node %p).", engine::GetFormID(actor), engine::GetFormID(weapon), engine::IsWeaponOut(actor), engine::IsUndroppable(weapon), engine::IsEmbedded(weapon), engine::HasHighProcess(actor), engine::GetWeaponNode(actor), engine::GetProcessWeaponNode(process), engine::GetProcessProjectileNode(process));
	}

	// Logs if an actor still has the weapon equipped after a grip dropped the weapon.
	//
	// Thread: Main
	void LogDropResult(void* actor, void* weapon) {
		if (engine::GetEquippedWeapon(actor) != weapon) {
			return;
		}
		
		SDG_LOG("Drop %08X: Engine kept weapon %08X.", engine::GetFormID(actor), engine::GetFormID(weapon));
	}

}
