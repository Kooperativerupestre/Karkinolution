#include <chrono>
#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>
#include <iterator>
#include <shared/kloggin/async_worker.hpp>
#include <shared/kloggin/log_dispatcher.hpp>
#include <shared/kloggin/log_queue.hpp>
#include <shared/kloggin/sink/file_sink.hpp>
#include <stdexcept>
#include <string>

namespace {
	class FailingConsoleSink {
		public:

			void write(const std::string &) {
				throw std::runtime_error("console write failed");
			}
	};
} // namespace

TEST(KLogginAsyncWorker, WritesToFileAfterConsoleWriteThrows) {
	using File       = KShared::KLoggin::Sink::FileSink<KShared::KLoggin::Sink::Mb{1024}, 1, true>;
	using Dispatcher = KShared::KLoggin::LogDispatcher<FailingConsoleSink, File>;
	constexpr std::size_t MAX_QUEUE_LENGTH = 10;
	constexpr std::size_t MAX_QUEUE_SIZE   = 100;

	const auto path = std::filesystem::temp_directory_path()
		/ ("kloggin_async_worker_isolation_"
		   + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".log");

	{
		Dispatcher dispatcher;
		ASSERT_TRUE(dispatcher.emplace(FailingConsoleSink{}));
		ASSERT_TRUE(dispatcher.emplace(File(path)));

		KShared::KLoggin::LogQueue<MAX_QUEUE_LENGTH, MAX_QUEUE_SIZE> log_queue;
		ASSERT_EQ(log_queue.push("original message"), KShared::KLoggin::LogQueuePushOutput::Ok);
		log_queue.close();

		KShared::KLoggin::AsyncWorker<Dispatcher, MAX_QUEUE_LENGTH, MAX_QUEUE_SIZE> worker(dispatcher, log_queue);
		worker.shutdown();
	}

	std::ifstream     input(path);
	const std::string contents{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
	input.close();
	EXPECT_EQ(contents, "original message\n");

	std::filesystem::remove(path);
}
