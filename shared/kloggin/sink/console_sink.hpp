#pragma once

#include "shared/kloggin/sink/sink_interface.hpp"

#include <cstdint>
#include <iostream>
#include <string>
#include <syncstream>

namespace KShared {
	namespace KLoggin::Sink {

		enum class ConsoleSinkOutput : uint8_t {
			STDOUT,
			STDERR
		};

		class ConsoleSink {
			private:

				// Note: this is an issue specific to libc++ compatibility.
				// This stream is intended to solve a known issue. In tests that use functions or classes
				// that rely on the logger, the destruction of the osyncstream singleton may occur before
				// the queue is shut down.
				// What happens as a result? The singleton is destroyed, the Logger destructor is called,
				// and it starts calling ConsoleSink::write() for the remaining messages. However, a
				// use-after-destroy data race occurs because the osyncstream responsible for synchronizing
				// these operations has already been destroyed. The solution was to take advantage of the
				// reverse order in which members are destroyed.
				//
				// However, the current implementation has an important limitation: the ConsoleSink must
				// be constructed before the Logger. This is currently true across all modules (they all
				// initialize the dispatcher before creating the logger). However, if a LogDispatcher is
				// created, passed to the Logger, and an emplace operation is performed on it for any
				// reason to add a new ConsoleSink, this mechanism will no longer work, because the
				// osyncstream will have been declared after the logger, bringing back the original issue.
				//
				// The current implementation will be further developed so that the Logger uses an
				// immutable std::tuple, making this kind of error architecturally impossible.
				std::osyncstream  stream{std::cout};
				ConsoleSinkOutput output_mode;

			public:

				ConsoleSink(ConsoleSinkOutput output_mode)
					: output_mode(output_mode) {}

				void write(const std::string &message);
		};

		static_assert(Sink<ConsoleSink>);
	} // namespace KLoggin::Sink
} // namespace KShared