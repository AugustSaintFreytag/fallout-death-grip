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

	// Returns true for a reference that AI must not take items from.
	bool HasNoAIAcquireFlag(void* reference) {
		return (Field<std::uint32_t>(reference, kForm_Flags) & kFormFlag_NoAIAcquire) != 0;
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

	// Returns the condition of a reference in health points, or -1 for a reference without health.
	float GetHealth(void* reference) {
		using GetHealthFn = float(__thiscall*)(void* reference);

		return reinterpret_cast<GetHealthFn>(kRefr_GetHealth)(reference);
	}

	// Sets the condition of an item reference in health points.
	void SetHealth(void* reference, float health) {
		using SetHealthFn = void(__thiscall*)(void* extraDataList, float health);

		void* extraDataList = static_cast<std::uint8_t*>(reference) + kRefr_ExtraDataList;
		reinterpret_cast<SetHealthFn>(kExtraDataList_SetHealth)(extraDataList, health);
	}

}
