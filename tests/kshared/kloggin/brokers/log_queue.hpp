#pragma once

#include "shared/kloggin/log_queue.hpp"
#include "shared/math/stats/compile_values.hpp"

#include <cstdint>
#include <queue>
#include <string>

namespace KShared {
	namespace Testing {
		namespace Brokers {
			class LogQueueBroker {
				public:

					template <std::size_t MaxLength, std::size_t MaxSize>
					static bool get_closed(const KShared::KLoggin::LogQueue<MaxLength, MaxSize> &queue) {
						return queue.closed;
					}

					template <std::size_t MaxLength, std::size_t MaxSize>
					static Math::LV::CT::NonNegativeValue<uint64_t>
					get_size_bytes(const KShared::KLoggin::LogQueue<MaxLength, MaxSize> &queue) {
						return queue.size_bytes;
					}

					template <std::size_t MaxLength, std::size_t MaxSize>
					static const std::queue<std::string> &
					get_underlying_queue(const KShared::KLoggin::LogQueue<MaxLength, MaxSize> &queue) {
						return queue.queue;
					}
			};
		} // namespace Brokers
	} // namespace Testing
} // namespace KShared
