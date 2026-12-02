#pragma once

namespace sdg::hooks {

	bool InstallDropHooks();

	void DropWeapon(void* actor);

	void* DropGrippedWeapon(void* actor);

}
