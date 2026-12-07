#pragma once

#include "shared/kloggin/sink/sink_interface.hpp"

#include <cstdint>
#include <string>

namespace KShared {
	namespace KLoggin::Sink {

		enum class ConsoleSinkOutput : uint8_t {
			STDOUT,
			STDERR
		};

		class ConsoleSink {
			private:

				ConsoleSinkOutput output_mode;

			public:

				ConsoleSink(ConsoleSinkOutput output_mode)
					: output_mode(output_mode) {}

				void write(const std::string &message);
		};

		static_assert(Sink<ConsoleSink>);
	} // namespace KLoggin::Sink
} // namespace KShared