#include "engine/forms.h"

#include "engine/addresses.h"
#include "utils/memory.h"

namespace sdg::engine {

	using mem::Field;

	// Returns the loaded form or reference with the given form ID, or null.
	void* LookupForm(std::uint32_t formID) {
		using LookupFormByIDFn = void*(__cdecl*)(std::uint32_t formID);

		return reinterpret_cast<LookupFormByIDFn>(kLookupFormByID)(formID);
	}

	std::uint32_t GetFormID(void* form) {
		if (!form) {
			return 0;
		}

		return Field<std::uint32_t>(form, kForm_RefID);
	}

	std::uint8_t GetFormType(void* form) {
		if (!form) {
			return 0;
		}

		return Field<std::uint8_t>(form, kForm_TypeID);
	}

	void* GetBaseForm(void* reference) {
		if (!reference) {
			return nullptr;
		}

		return Field<void*>(reference, kRefr_BaseForm);
	}

	Vector3 GetPosition(void* reference) {
		return Field<Vector3>(reference, kRefr_Position);
	}

	void* GetPlayer() {
		return mem::Global<void*>(kPlayerSingleton);
	}

}
