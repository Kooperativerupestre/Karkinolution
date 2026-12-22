#include "karkinolution/networking/client_side/client/request_queue.hpp"

#include "karkinolution/logger.hpp"
#include "shared/core/error.hpp"

#include <format>

namespace Karkinolution::Networking::ClientSide::Protocol {
	bool RequestQueue::add(std::span<const std::byte> bytes) {
		std::lock_guard lock{mutex};

		if (queue.size() >= MAX_REQUEST_QUEUE_SIZE) {
			logger.log<LogLevel::Warning>(
				std::format("Client rejected outbound request because the queue is full (capacity: {})",
							MAX_REQUEST_QUEUE_SIZE));
			return false;
		}

		queue.emplace(bytes.begin(), bytes.end());
		return true;
	}

	std::optional<std::vector<std::byte>> RequestQueue::pop_front() {
		std::lock_guard lock{mutex};
		if (queue.empty()) {
			return std::nullopt;
		}

		auto front = std::move(queue.front());
		queue.pop();
		return front;
	}

	void RequestQueue::clear() {
		std::lock_guard                    lock{mutex};
		std::queue<std::vector<std::byte>> empty;
		std::swap(queue, empty);
	}
} // namespace Karkinolution::Networking::ClientSide::Protocol
