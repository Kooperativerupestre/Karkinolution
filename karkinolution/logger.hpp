#pragma once

#include "shared/kloggin/levels.hpp"
#include "shared/kloggin/logger.hpp"
#include "shared/kloggin/sink/console_sink.hpp"
#include "shared/kloggin/sink/file_sink.hpp"

namespace Karkinolution {
	inline KShared::KLoggin::Logger logger{
		KShared::KLoggin::Sink::ConsoleSink{KShared::KLoggin::Sink::ConsoleSinkOutput::STDOUT},
		KShared::KLoggin::Sink::FileSink{"karkinolution_core.log", true, KShared::KLoggin::Sink::Mib{5}, 3}};

	using LogLevel = KShared::KLoggin::Level;

} // namespace Karkinolution