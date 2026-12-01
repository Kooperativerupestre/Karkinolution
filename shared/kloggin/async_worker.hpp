#pragma once
#include "shared/kloggin/log_queue.hpp"

#include <cstddef>
#include <shared/kloggin/sink/sink_interface.hpp>
#include <thread>

namespace KShared {
	namespace KLoggin {
		template <Sink::Sink T, std::size_t MaxLogQueueLength, std::size_t MaxLogQueueSize> class AsyncWorker {
			private:

				T                                            &sink;
				LogQueue<MaxLogQueueLength, MaxLogQueueSize> &log_queue;


				std::jthread thread;

			public:

				AsyncWorker(T &sink, LogQueue<MaxLogQueueLength, MaxLogQueueSize> &log_queue)
					: sink(sink)
					, log_queue(log_queue)
					, thread([this] {
						run();
					}) {}

				void run() {
					while (const auto response = log_queue.await_and_pop()) {
						sink.write(*response);
					}
				}
		};
	} // namespace KLoggin
} // namespace KShared