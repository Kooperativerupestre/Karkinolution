#include <chrono>
#include <karkinolution/networking/async_operations_running.hpp>

namespace Karkinolution {
	namespace Networking {
		void AsyncOperationsRunning::increment() {
			std::lock_guard lock{mutex};
			count++;
		}

		void AsyncOperationsRunning::decrement() {
			std::lock_guard lock{mutex};
			count--;
			if (count == 0) {
				cv.notify_all();
			}
		}

		int AsyncOperationsRunning::load() {
			std::lock_guard lock{mutex};
			return count;
		}

		void AsyncOperationsRunning::wait_until_zero() {
			std::unique_lock lock{mutex};
			cv.wait(lock, [this] {
				return count == 0;
			});
		}

		bool AsyncOperationsRunning::await_until_zero(std::chrono::seconds timeout) {
			std::unique_lock lock{mutex};
			cv.wait_for(lock, timeout, [this] {
				return count == 0;
			});
			return count == 0;
		}

		bool AsyncOperationsRunning::await_until_zero(std::chrono::milliseconds timeout) {
			std::unique_lock lock{mutex};
			cv.wait_for(lock, timeout, [this] {
				return count == 0;
			});
			return count == 0;
		}

		bool AsyncOperationsRunning::await_until_zero(std::chrono::minutes timeout) {
			std::unique_lock lock{mutex};
			cv.wait_for(lock, timeout, [this] {
				return count == 0;
			});
			return count == 0;
		}
	} // namespace Networking
} // namespace Karkinolution