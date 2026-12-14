#pragma once

#include "shared/kloggin/levels.hpp"
#include "shared/kloggin/logger.hpp"

#include <shared/kloggin/log_dispatcher.hpp>
#include <shared/kloggin/sink/console_sink.hpp>

namespace KShared {
	inline KShared::KLoggin::Logger kshared_logger{[] {
		KShared::KLoggin::LogDispatcher dispatcher;
		dispatcher.emplace(KShared::KLoggin::Sink::ConsoleSink{KShared::KLoggin::Sink::ConsoleSinkOutput::STDOUT});
		return dispatcher;
	}()};

	using LogLevel = KLoggin::Level;

} // namespace KShared