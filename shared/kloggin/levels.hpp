#pragma once

#include <cstdint>
#include <string>
#include <utility>

namespace KShared {
	namespace KLoggin {
		// The names in this class must not be uppercase because they collided with MSVC compiler macros.
		// Further details:
		// Environment: CI
		// Compiler: MSVC
		// Language standard: C++23
		// The commit that introduced the failure was 483b2b5 (the errors likely existed since the commit
		// that introduced logging into the system, 34fc071).
		enum class Level : uint8_t {
			Trace   = 0,
			Debug   = 1,
			Info    = 2,
			Warning = 3,
			Error   = 4
		};

		template <Level L> std::string level_to_string() {
			switch (L) {
				case Level::Trace:
					return "TRACE";
				case Level::Debug:
					return "DEBUG";
				case Level::Error:
					return "ERROR";
				case Level::Warning:
					return "WARNING";
				case Level::Info:
					return "INFO";
				default:
					std::unreachable();
			}
		}
	} // namespace KLoggin
} // namespace KShared