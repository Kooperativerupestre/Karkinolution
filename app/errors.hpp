#pragma once

#include "shared/core/error.hpp"

#include <string>

namespace KApp {
	class AppError : public KShared::Errors::SimulationError {
		public:

			explicit AppError(const std::string &message)
				: KShared::Errors::SimulationError(message) {}
	};
} // namespace KApp