#pragma once

#include "engine/havok.h"

#include <optional>

namespace sdg::grip {

	std::optional<engine::BodyVelocity> GetHandVelocity(void* actor);

	void SeparateFromBody(void* actor, void* droppedWeapon, const std::optional<engine::BodyVelocity>& handVelocity);

	void UpdateSeparations();

	void ClearSeparations();

}
