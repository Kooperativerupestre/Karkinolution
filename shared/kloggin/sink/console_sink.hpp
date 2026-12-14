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


				// I'm temporarily commenting out this function in this commit to test whether I can create a
				// reproducible regression test for this error. I'm doing this because I can't test libc++ locally and
				// have to rely on CI to run this integration test.

				// std::osyncstream  stream{std::cout};
				ConsoleSinkOutput output_mode;

			public:

				ConsoleSink(ConsoleSinkOutput output_mode)
					: output_mode(output_mode) {}

				void write(const std::string &message);
		};

		static_assert(Sink<ConsoleSink>);
	} // namespace KLoggin::Sink
} // namespace KShared