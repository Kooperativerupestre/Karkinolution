#pragma once

#include "shared/kloggin/async_worker.hpp"
#include "shared/kloggin/levels.hpp"
#include "shared/kloggin/log_queue.hpp"
#include "shared/kloggin/sink/sink_interface.hpp"

#include <cstddef>
#include <sstream>
#include <string>
#include <utility>

namespace KShared {
	namespace KLoggin {

		template <Sink::Sink T, Level LevelThreshold = Level::Debug> class Logger {
			private:

				static constexpr std::size_t MAX_LENGTH = 1000;
				static constexpr std::size_t MAX_SIZE   = 5000;

				T sink_;


				LogQueue<MAX_LENGTH, MAX_SIZE>       log_queue;
				AsyncWorker<T, MAX_LENGTH, MAX_SIZE> worker;

				template <Level L> std::string make_message(const std::string &message) {
					std::ostringstream stream;
					stream << '[' << level_to_string<L>() << "] - " << message;
					return stream.str();
				}


			public:


				Logger(T &&sink)
					: sink_(std::move(sink))
					, worker(sink_, log_queue) {}

				template <Level L> constexpr bool is_showing() const {
					return L >= LevelThreshold;
				}

				template <Level L> void log(const std::string &message) {
					if (is_showing<L>()) {
						log_queue.push(make_message<L>(message));
					}
				}

				template <Level L> void log(std::string &&message) {
					if (is_showing<L>()) {
						log_queue.push(make_message<L>(std::move(message)));
					}
				}

				void shutdown() {
					log_queue.close();

					worker.shutdown();
				}

				~Logger() {
					shutdown();
				}
		};
	} // namespace KLoggin
} // namespace KShared