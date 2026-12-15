#pragma once

#include "shared/core/error.hpp"

#include <string>

namespace Opsiamethystos {
	class OpsiamethystosError : public KShared::Errors::SimulationError {
		public:

			explicit OpsiamethystosError(const std::string &message)
				: KShared::Errors::SimulationError{message} {}
	};
} // namespace Opsiamethystos