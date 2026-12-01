#pragma once
#include <shared/kloggin/logger.hpp>
#include <shared/kloggin/sink/console_sink.hpp>

namespace Opsiamethystos {
	inline KShared::KLoggin::Logger<
		KShared::KLoggin::Sink::ConsoleSink<KShared::KLoggin::Sink::ConsoleSinkOutput::STDOUT>>
		opsiamethystos_logger{};

} // namespace Opsiamethystos