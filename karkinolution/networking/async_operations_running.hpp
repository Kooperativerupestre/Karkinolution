#pragma once

#include <chrono>
#include <condition_variable>
#include <mutex>

namespace Karkinolution {
	namespace Networking {
		class AsyncOperationsRunning {
			private:

				std::mutex              mutex;
				int                     count = 0;
				std::condition_variable cv;

			public:

				void increment();
				void decrement();
				int  load();
				void wait_until_zero();

				// Returns whether the counter was zero upon completion.
				bool await_until_zero(std::chrono::seconds timeout);
				// Returns whether the counter was zero upon completion.
				bool await_until_zero(std::chrono::milliseconds timeout);
				// Returns whether the counter was zero upon completion.
				bool await_until_zero(std::chrono::minutes timeout);
		};
	} // namespace Networking
} // namespace Karkinolution
