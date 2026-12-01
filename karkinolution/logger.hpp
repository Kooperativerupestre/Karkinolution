#pragma once

#include "shared/kloggin/levels.hpp"
#include "shared/kloggin/logger.hpp"
#include "shared/kloggin/sink/console_sink.hpp"

#include <utility>

namespace Karkinolution {
	inline KShared::KLoggin::Logger<
		KShared::KLoggin::Sink::ConsoleSink<KShared::KLoggin::Sink::ConsoleSinkOutput::STDOUT>>
		logger{};

	using LogLevel = KShared::KLoggin::Level;

} // namespace Karkinolution