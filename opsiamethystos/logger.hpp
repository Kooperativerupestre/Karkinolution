#pragma once
#include <shared/kloggin/log_dispatcher.hpp>
#include <shared/kloggin/logger.hpp>
#include <shared/kloggin/sink/console_sink.hpp>

namespace Opsiamethystos {
	inline KShared::KLoggin::Logger opsiamethystos_logger{[] {
		KShared::KLoggin::LogDispatcher<> dispatcher;
		dispatcher.emplace(KShared::KLoggin::Sink::ConsoleSink<KShared::KLoggin::Sink::ConsoleSinkOutput::STDOUT>{});
		return dispatcher;
	}()};

} // namespace Opsiamethystos