#pragma once

#include "shared/core/error.hpp"

#include <string>

namespace KShared {
	namespace Ownership {
		class BadGiftAccess : public Errors::SimulationError {
			public:

				explicit BadGiftAccess(const std::string &message)
					: Errors::SimulationError(message) {}
		};
	} // namespace Ownership

} // namespace KShared