#include "shared/kloggin/sink/console_sink.hpp"

#include <iostream>
#include <shared/kloggin/sink/file_sink.hpp>
#include <string>
#include <syncstream>
#include <utility>

namespace KShared {
	namespace KLoggin {
		namespace Sink {
			void ConsoleSink::write(const std::string &message) {
				if (output_mode == ConsoleSinkOutput::STDERR) {
					std::osyncstream(std::cerr) << message << '\n';
					return;
				} else if (output_mode == ConsoleSinkOutput::STDOUT) {
					std::osyncstream(std::cout) << message << '\n';
					return;
				}
				std::unreachable();
			}
		} // namespace Sink
	} // namespace KLoggin
} // namespace KShared
