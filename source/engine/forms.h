#pragma once

#include "utils/vector3.h"

#include <cstdint>

namespace sdg::engine {

	void* LookupForm(std::uint32_t formID);

	std::uint32_t GetFormID(void* form);
	std::uint8_t GetFormType(void* form);

	void* GetBaseForm(void* reference);
	Vector3 GetPosition(void* reference);
	void* GetPlayer();

}
