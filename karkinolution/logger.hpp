#pragma once

#include "shared/kloggin/levels.hpp"
#include "shared/kloggin/log_dispatcher.hpp"
#include "shared/kloggin/logger.hpp"
#include "shared/kloggin/sink/console_sink.hpp"
#include "shared/kloggin/sink/file_sink.hpp"

#include <filesystem>
#include <utility>

namespace Karkinolution {
	inline KShared::KLoggin::Logger logger{[] {
		KShared::KLoggin::LogDispatcher dispatcher;
		dispatcher.emplace(KShared::KLoggin::Sink::ConsoleSink{KShared::KLoggin::Sink::ConsoleSinkOutput::STDOUT});
		dispatcher.emplace(
			KShared::KLoggin::Sink::FileSink{"karkinolution_core.log", true, KShared::KLoggin::Sink::Mib{5}, 3});
		return dispatcher;
	}()};

	using LogLevel = KShared::KLoggin::Level;

} // namespace Karkinolution