#pragma once

#include "grip/barrel_aim.h"

namespace sdg::hooks {

	bool InstallFireHooks();

	int FireWeapon(void* actor, void* weapon, const grip::BarrelAim* barrelAim);

}
