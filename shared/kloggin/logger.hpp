#pragma once

#include "shared/kloggin/async_worker.hpp"
#include "shared/kloggin/levels.hpp"
#include "shared/kloggin/log_queue.hpp"

#include <chrono>
#include <cstddef>
#include <cstdio>
#include <ctime>
#include <sstream>
#include <string>
#include <thread>
#include <utility>

namespace KShared {

	namespace KLoggin {

		template <typename T, Level LevelThreshold = Level::Debug> class Logger {
			private:

				static constexpr std::size_t MAX_LENGTH = 1000;
				static constexpr std::size_t MAX_SIZE   = 5000;

				T dispatcher_;


				LogQueue<MAX_LENGTH, MAX_SIZE>       log_queue;
				AsyncWorker<T, MAX_LENGTH, MAX_SIZE> worker;

				std::string make_timestamp() {
					using namespace std::chrono;

					const auto        now = system_clock::now();
					const auto        ms  = duration_cast<milliseconds>(now.time_since_epoch()) % 1000;
					const std::time_t t   = system_clock::to_time_t(now);

					std::tm tm{};
#if defined(_WIN32)
					localtime_s(&tm, &t);
#else
					localtime_r(&t, &tm);
#endif

					char buf[16];
					std::snprintf(buf,
								  sizeof buf,
								  "%02d:%02d:%02d.%03d",
								  tm.tm_hour,
								  tm.tm_min,
								  tm.tm_sec,
								  static_cast<int>(ms.count()));
					return buf;
				}

				template <Level L> std::string make_message(const std::string &message) {
					std::ostringstream stream;
					stream << '[' << make_timestamp() << "] " << "[Thread ID: " << std::this_thread::get_id() << "] "
						   << '[' << level_to_string<L>() << "] - " << message;
					return stream.str();
				}


			public:


				Logger(T &&dispatcher)
					: dispatcher_(std::move(dispatcher))
					, worker(dispatcher_, log_queue) {}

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