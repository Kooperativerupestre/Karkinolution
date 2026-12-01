#pragma once
#include <shared/kloggin/logger.hpp>
#include <shared/kloggin/sink/console_sink.hpp>

namespace Opsiamethystos {
	inline KShared::KLoggin::Sink::ConsoleSink<KShared::KLoggin::Sink::ConsoleSinkOutput::STDOUT> _console_{};
	inline KShared::KLoggin::Logger opsiamethystos_logger{std::move(_console_)};

} // namespace Opsiamethystos