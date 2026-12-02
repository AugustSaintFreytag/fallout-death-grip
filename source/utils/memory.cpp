#include "utils/memory.h"

#include <Windows.h>

#include <cstring>

namespace sdg::mem {

	// Overwrites code at the given address with replacement bytes.
	// Bails and returns false on byte mismatch.
	//
	// Thread: Main
	bool PatchBytes(std::uintptr_t address, const std::uint8_t* expectedBytes, const std::uint8_t* replacementBytes, std::size_t numberOfBytes) {
		auto* code = reinterpret_cast<std::uint8_t*>(address);

		// Another plugin may have patched this section already.
		if (std::memcmp(code, expectedBytes, numberOfBytes) != 0) {
			return false;
		}

		DWORD previousProtection = 0;

		if (!VirtualProtect(code, numberOfBytes, PAGE_EXECUTE_READWRITE, &previousProtection)) {
			return false;
		}

		std::memcpy(code, replacementBytes, numberOfBytes);
		VirtualProtect(code, numberOfBytes, previousProtection, &previousProtection);
		FlushInstructionCache(GetCurrentProcess(), code, numberOfBytes);

		return true;
	}

	// Replaces instructions at the given address with a call to the target function, padded with NOPs.
	// Bails and returns false on byte mismatch.
	//
	// Thread: Main
	bool ReplaceWithCall(std::uintptr_t address, const std::uint8_t* expectedBytes, std::size_t numberOfBytes, void* targetFunction) {
		constexpr std::uint8_t kCallOpcode = 0xE8;
		constexpr std::uint8_t kNopOpcode = 0x90;
		constexpr std::size_t kCallSize = 5;
		constexpr std::size_t kMaxNumberOfBytes = 16;

		if (numberOfBytes < kCallSize || numberOfBytes > kMaxNumberOfBytes) {
			return false;
		}

		std::uint8_t replacementBytes[kMaxNumberOfBytes];
		const auto relativeTarget = static_cast<std::int32_t>(reinterpret_cast<std::uintptr_t>(targetFunction) - (address + kCallSize));

		replacementBytes[0] = kCallOpcode;
		std::memcpy(replacementBytes + 1, &relativeTarget, sizeof(relativeTarget));
		std::memset(replacementBytes + kCallSize, kNopOpcode, numberOfBytes - kCallSize);

		return PatchBytes(address, expectedBytes, replacementBytes, numberOfBytes);
	}

	// Redirects the call instruction at the given address to the replacement function.
	// Returns the previous call target, or 0 if the instruction is not a call.
	//
	// Thread: Main
	std::uintptr_t RedirectCall(std::uintptr_t callAddress, void* replacementFunction) {
		constexpr std::uint8_t kCallOpcode = 0xE8;
		constexpr std::size_t kCallSize = 5;

		auto* instruction = reinterpret_cast<std::uint8_t*>(callAddress);

		if (instruction[0] != kCallOpcode) {
			return 0;
		}

		auto* relativeTarget = reinterpret_cast<std::int32_t*>(callAddress + 1);
		const std::uintptr_t nextInstruction = callAddress + kCallSize;

		// Another plugin may have redirected the call already, keep call chain intact.
		const std::uintptr_t previousTarget = nextInstruction + *relativeTarget;

		DWORD previousProtection = 0;

		if (!VirtualProtect(relativeTarget, sizeof(std::int32_t), PAGE_EXECUTE_READWRITE, &previousProtection)) {
			return 0;
		}

		*relativeTarget = static_cast<std::int32_t>(reinterpret_cast<std::uintptr_t>(replacementFunction) - nextInstruction);
		VirtualProtect(relativeTarget, sizeof(std::int32_t), previousProtection, &previousProtection);
		FlushInstructionCache(GetCurrentProcess(), instruction, kCallSize);

		return previousTarget;
	}

}
