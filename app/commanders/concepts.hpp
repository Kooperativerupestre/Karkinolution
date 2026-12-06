#pragma once

#include "app/networking/concepts.hpp"

namespace KApp {
	namespace Commanders {
		template <typename T>
		concept CanHandleConnectionsAndRequestWorld = requires {
			requires Networking::CanHandleConnection<T>;
			requires Networking::CanRequestWorldScope<T>;
		};
	} // namespace Commanders
} // namespace KApp