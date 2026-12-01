#pragma once
#include "shared/kloggin/log_queue.hpp"

#include <cstddef>
#include <exception>
#include <iostream>
#include <shared/kloggin/sink/sink_interface.hpp>
#include <string>
#include <thread>

namespace KShared {
	namespace KLoggin {
		template <Sink::Sink T, std::size_t MaxLogQueueLength, std::size_t MaxLogQueueSize> class AsyncWorker {
			private:

				static constexpr std::size_t MAX_WRITE_RETRIES =
					10; // This value represents the maximum number of retries, including the initial retry and any
						// subsequent retries caused by errors during those attempts.

				T                                            &sink;
				LogQueue<MaxLogQueueLength, MaxLogQueueSize> &log_queue;


				std::jthread thread;

				void on_write_error(const std::string &error, const std::string &original_log) {
					std::size_t retries       = 0;
					std::string current_error = error;

					while (retries < MAX_WRITE_RETRIES) {
						++retries;

						try {
							sink.write(
								std::format("[FATAL - Error while writing on sink] - what() -> {}", current_error));

							sink.write(std::format("Retry {}, trying to write the message again...", retries));

							sink.write(original_log);
							return;
						} catch (const std::exception &exception) {
							current_error = exception.what();
						} catch (...) {
							current_error = "Unknown exception";
						}
					}

					std::cerr << std::format("[FATAL] - Exceeded the limit of retries - Original message: {}\n",
											 original_log);
				}

				void secure_write(const std::string &message) {
					try {
						sink.write(message);
					} catch (const std::exception &exception) {
						on_write_error(exception.what(), message);
					}
				}

				void on_error(const std::string &message, const std::string &extra) {
					secure_write(std::format("[FATAL - {}] - {}", extra, message));
				}

				void on_error(const std::string &extra) {
					secure_write(std::format("[FATAL - {}] - Unknown error", extra));
				}

			public:

				AsyncWorker(T &sink, LogQueue<MaxLogQueueLength, MaxLogQueueSize> &log_queue)
					: sink(sink)
					, log_queue(log_queue)
					, thread([this] {
						run();
					}) {}

				void run() noexcept {
					try {
						while (const auto response = log_queue.await_and_pop()) {
							secure_write(*response);
						}
					} catch (const std::exception &exception) {
						on_error(exception.what(), "Error while awaiting response");
					} catch (...) {
						on_error("Error while awaiting response");
					}
				}

				void shutdown() {
					if (thread.joinable()) {
						thread.join();
					}
				}
		};
	} // namespace KLoggin
} // namespace KShared