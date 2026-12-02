#pragma once

namespace sdg::log {

	void Open(const char* logPath);

	void Write(const char* format, ...);

}

#define SDG_LOG(...) ::sdg::log::Write(__VA_ARGS__)
