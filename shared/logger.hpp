#pragma once

#include "shared/kloggin/logger.hpp"

#include <shared/kloggin/sink/console_sink.hpp>

namespace KShared {
	inline KShared::KLoggin::Logger<
		KShared::KLoggin::Sink::ConsoleSink<KShared::KLoggin::Sink::ConsoleSinkOutput::STDOUT>>
		kshared_logger{};

} // namespace KShared