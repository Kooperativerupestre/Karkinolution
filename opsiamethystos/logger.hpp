#pragma once
#include <shared/kloggin/logger.hpp>
#include <shared/kloggin/sink/console_sink.hpp>

namespace Opsiamethystos {
	inline KShared::KLoggin::Logger opsiamethystos_logger{
		KShared::KLoggin::Sink::ConsoleSink{KShared::KLoggin::Sink::ConsoleSinkOutput::STDOUT}};

} // namespace Opsiamethystos