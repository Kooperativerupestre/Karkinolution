#pragma once

#include <cstddef>
#include <optional>
#include <queue>

namespace Karkinolution {
	namespace Networking {
		namespace ServerSide {
			namespace Connection {
				template <typename Response> class ResponseQueue {
					private:

						std::queue<Response>         queue;
						static constexpr std::size_t MAX_QUEUE_SIZE = 50;

						bool exceed_max_size() {
							return queue.size() + 1 > MAX_QUEUE_SIZE;
						}

					public:

						bool constexpr empty() const {
							return queue.empty();
						}

						std::size_t constexpr size() const {
							return queue.size();
						}

						bool add(Response &&response) {
							if (exceed_max_size()) {
								return false;
							}
							queue.push(std::move(response));
							return true;
						}

						std::optional<Response> pop_front() {
							if (queue.empty()) {
								return std::nullopt;
							}

							Response response = std::move(queue.front());
							queue.pop();

							return response;
						}
				};
			} // namespace Connection
		} // namespace ServerSide
	} // namespace Networking
} // namespace Karkinolution