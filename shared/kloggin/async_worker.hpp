#pragma once
#include "shared/kloggin/log_dispatcher.hpp"
#include "shared/kloggin/log_queue.hpp"

#include <cstddef>
#include <exception>
#include <format>
#include <iostream>
#include <string>
#include <thread>
#include <utility>

namespace KShared {
	namespace KLoggin {
		template <typename T, std::size_t MaxLogQueueLength, std::size_t MaxLogQueueSize> class AsyncWorker {
			private:

				static constexpr std::size_t MAX_WRITE_RETRIES =
					10; // This value represents the maximum number of retries, including the initial retry and any
						// subsequent retries caused by errors during those attempts.

				T                                            &dispatcher;
				LogQueue<MaxLogQueueLength, MaxLogQueueSize> &log_queue;


				std::jthread thread;

				template <typename Write>
				void on_write_error(const std::string &error, const std::string &original_log, Write write) {
					std::size_t retries       = 0;
					std::string current_error = error;

					while (retries < MAX_WRITE_RETRIES) {
						++retries;

						try {
							if (!write(std::format("[FATAL - Error while writing on sink] - what() -> {}",
												   current_error))) {
								return;
							}

							if (!write(std::format("Retry {}, trying to write the message again...", retries))) {
								return;
							}

							if (!write(original_log)) {
								return;
							}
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

				template <typename Write> void secure_write(Write write, const std::string &message) {
					try {
						write(message);
					} catch (const std::exception &exception) {
						on_write_error(exception.what(), message, write);
					} catch (...) {
						on_write_error("Unknown exception", message, write);
					}
				}

				void write_to_sinks(const std::string &message) {
					secure_write(
						[this](const std::string &entry) {
							return dispatcher.console_write(entry);
						},
						message);
					secure_write(
						[this](const std::string &entry) {
							return dispatcher.file_write(entry);
						},
						message);
				}

				void on_error(const std::string &message, const std::string &extra) {
					write_to_sinks(std::format("[FATAL - {}] - {}", extra, message));
				}

				void on_error(const std::string &extra) {
					write_to_sinks(std::format("[FATAL - {}] - Unknown error", extra));
				}

			public:

				AsyncWorker(T &dispatcher, LogQueue<MaxLogQueueLength, MaxLogQueueSize> &log_queue)
					: dispatcher(dispatcher)
					, log_queue(log_queue)
					, thread([this] {
						run();
					}) {}

				void run() noexcept {
					try {
						while (const auto response = log_queue.await_and_pop()) {
							write_to_sinks(*response);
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