#pragma once

#include "shared/kloggin/logger.hpp"

#include <shared/kloggin/sink/console_sink.hpp>
#include <utility>

namespace KShared {
	inline KShared::KLoggin::Sink::ConsoleSink<KShared::KLoggin::Sink::ConsoleSinkOutput::STDOUT> _console_{};
	inline KShared::KLoggin::Logger kshared_logger{std::move(_console_)};


} // namespace KShared