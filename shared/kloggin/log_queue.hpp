#pragma once
#include <condition_variable>
#include <cstdint>
#include <iostream>
#include <mutex>
#include <optional>
#include <queue>
#include <shared/math/stats/compile_values.hpp>
#include <string>
#include <utility>

namespace KShared {
	namespace Testing {
		namespace Brokers {
			class LogQueueBroker;
		} // namespace Brokers
	} // namespace Testing
} // namespace KShared

namespace KShared {
	namespace KLoggin {
		using Math::LV::CT::NonNegativeValue;

		enum class LogQueuePushOutput : uint8_t {
			LengthOverflow,
			SizeOverflow,
			Ok,
			QueueWasClosed
		};

		class LogQueueBroker;

		// MaxLength -> The maximum number of log messages
		// MaxSize -> The maximum number of bytes, accounting for each string's size
		template <std::size_t MaxLength, std::size_t MaxSize> class LogQueue {
				friend KShared::Testing::Brokers::LogQueueBroker;

			private:

				mutable std::mutex         mutex;
				std::queue<std::string>    queue;
				NonNegativeValue<uint64_t> size_bytes; // The total size in bytes of all strings combined

				bool closed = false; // Indicates whether the queue accepts new log messages

				std::condition_variable
					awaiter; // The mechanism used to put the calling thread to sleep until a log message arrives

				LogQueuePushOutput get_push_output_unlocked_(const std::string &message) {
					if (message.size() > MaxSize - size_bytes.value()) {
						return LogQueuePushOutput::SizeOverflow;
					} else if (queue.size() + 1 > MaxLength) {
						return LogQueuePushOutput::LengthOverflow;
					} else if (closed) {
						return LogQueuePushOutput::QueueWasClosed;
					}
					return LogQueuePushOutput::Ok;
				}

				// Returns nullopt if the queue was empty
				std::optional<std::string> pop_unlocked_() {
					if (queue.empty()) {
						return std::nullopt;
					}

					const std::string element = std::move(queue.front());

					size_bytes -= element.size();
					queue.pop();
					return element;
				}

			public:

				LogQueue()
					: size_bytes(0) {}

				// Returns whether the queue was already closed
				bool close() {
					{
						std::lock_guard lock{mutex};

						const auto was_closed = closed;
						closed                = true;

						if (was_closed) {
							return true;
						}
					}

					awaiter.notify_all();
					return false;
				}

				// Returns whether the queue was already open
				bool wake_up() {
					std::lock_guard lock{mutex};

					const auto was_woken = !closed;

					closed = false;
					awaiter.notify_all();
					return was_woken;
				}

				// Serves the same purpose as the STL size() function
				std::size_t length() const {
					std::lock_guard lock{mutex};
					return queue.size();
				}

				// Unlike the STL size() function, this returns the current queue size in bytes
				NonNegativeValue<uint64_t> size() const {
					std::lock_guard lock{mutex};
					return size_bytes;
				}

				bool empty() const {
					std::lock_guard lock{mutex};
					return queue.empty();
				}

				// Returns nullopt if the queue was empty
				std::optional<std::string> pop() {
					std::lock_guard lock{mutex};
					return pop_unlocked_();
				}

				LogQueuePushOutput push(const std::string &message) {
					std::lock_guard lock{mutex};

					const auto output = get_push_output_unlocked_(message);

					if (output != LogQueuePushOutput::Ok) {
						return output;
					}

					queue.push(message);
					size_bytes += message.size();
					std::cout << "The size of the message being added is " << message.size() << "\n";
					awaiter.notify_one();
					return LogQueuePushOutput::Ok;
				};

				LogQueuePushOutput push(std::string &&message) {
					std::lock_guard lock{mutex};

					const auto output = get_push_output_unlocked_(message);

					if (output != LogQueuePushOutput::Ok) {
						return output;
					}

					queue.emplace(message);
					size_bytes += message.size();
					awaiter.notify_one();
					return LogQueuePushOutput::Ok;
				}

				void clear() {
					std::lock_guard lock{mutex};

					while (!queue.empty()) {
						queue.pop();
					}
					size_bytes.zero();
				}

				// Puts the calling thread to sleep until the logger receives a log message.
				// If nullopt is returned, the queue was closed and empty when the message was consumed.
				std::optional<std::string> await_and_pop() {
					std::unique_lock lock{mutex};

					awaiter.wait(lock, [&] {
						return !queue.empty() || closed;
					});
					return pop_unlocked_();
				}

				~LogQueue() {
					close();
				}
		};

	} // namespace KLoggin
} // namespace KShared
