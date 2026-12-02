#include "utils/threads.h"

#include <Windows.h>

#include <atomic>

namespace sdg::threads {

	namespace {

		std::atomic<DWORD> g_mainThreadId{0};

	}

	// Stores the calling thread as the main thread.
	void RememberMainThread() {
		g_mainThreadId.store(GetCurrentThreadId(), std::memory_order_relaxed);
	}

	// Returns true on the main thread.
	//
	// Thread: Any
	bool IsMainThread() {
		return GetCurrentThreadId() == g_mainThreadId.load(std::memory_order_relaxed);
	}

}
