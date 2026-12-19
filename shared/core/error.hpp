#pragma once
#include <stdexcept>
#include <string>

namespace KShared {
	namespace Errors {


		class SimulationError : public std::runtime_error {
			public:

				explicit SimulationError(const std::string &message)
					: std::runtime_error(message) {}
		};

		class OverflowError : public std::runtime_error {
			public:

				explicit OverflowError(const std::string &message)
					: std::runtime_error(message) {}
		};

		class InvariantError : public SimulationError {
			public:

				explicit InvariantError(const std::string &message)
					: SimulationError(message) {}
		};
	} // namespace Errors
} // namespace KShared
