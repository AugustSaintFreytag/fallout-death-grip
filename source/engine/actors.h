#pragma once

namespace sdg::engine {

	bool IsActor(void* reference);
	bool IsDead(void* actor);
	bool IsPlayerTeammate(void* actor);

	void* GetProcess(void* actor);
	bool HasHighProcess(void* actor);

	void* GetEquippedWeapon(void* actor);
	bool IsWeaponOut(void* actor);

	void* Get3D(void* reference);
	void* GetProjectileNode(void* actor);
	void* GetWeaponNode(void* actor);

	void* GetProcessWeaponNode(void* process);
	void* GetProcessProjectileNode(void* process);

}
