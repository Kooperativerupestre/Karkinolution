#pragma once
#include <shared/kloggin/sink/sink_interface.hpp>
#include <string>
#include <tuple>
#include <utility>

namespace KShared {
	namespace KLoggin {
		template <Sink::Sink... Sinks> class LogDispatcher {
			private:

				std::tuple<Sinks...> sinks_;

			public:

				LogDispatcher(Sinks... sinks)
					: sinks_(std::move(sinks)...) {}

				void write(const std::string &message) {
					std::apply(
						[&message](auto &... sinks) {
							(sinks.write(message), ...);
						},
						sinks_);
				}
		};

	} // namespace KLoggin
} // namespace KShared