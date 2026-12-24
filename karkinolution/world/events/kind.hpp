#pragma once
#include <cstdint>

// This file must be kept separate from event.hpp to prevent binary-related includes from having to
namespace Karkinolution {
	namespace World {
		namespace Events {
			// The event type.
			enum class Kind : uint8_t {
				DEATH  = 0,
				ATTACK = 1,
			};
		} // namespace Events
	} // namespace World
} // namespace Karkinolution
