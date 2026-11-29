#include <algorithm>
#include <array>
#include <barrier>
#include <cstddef>
#include <gtest/gtest.h>
#include <optional>
#include <shared/kloggin/log_queue.hpp>
#include <string>
#include <tests/kshared/kloggin/brokers/log_queue.hpp>
#include <thread>
using KShared::KLoggin::LogQueue;
using KShared::KLoggin::LogQueuePushOutput;
using KShared::Testing::Brokers::LogQueueBroker;

TEST(KLogginLogQueue, TestsWhetherSizeBytesIsUpdatedCorrectlyWhenAddingAndClearing) {
	KShared::KLoggin::LogQueue<1000, 1000> log_queue;

	ASSERT_EQ(LogQueueBroker::get_size_bytes(log_queue), 0);

	std::string message_A = "KARKINÓLUTION\n";

	std::size_t expected_size = message_A.size();

	log_queue.push(message_A);

	ASSERT_EQ(expected_size, log_queue.size().value());
	std::string message_B = "KSHARED";

	expected_size = message_A.size() + message_B.size();
	log_queue.push(message_B);
	ASSERT_EQ(expected_size, log_queue.size().value());

	log_queue.pop();
	ASSERT_EQ(message_B.size(), log_queue.size().value());

	log_queue.pop();
	ASSERT_EQ(0, log_queue.size().value());

	log_queue.push("I wonder");
	log_queue.push("Hell of a life");
	log_queue.clear();

	EXPECT_EQ(log_queue.size().value(), 0);
}

TEST(KLogginLogQueue, TestsWhetherByteAndLengthLimitsAreProperlyEnforced) {
	KShared::KLoggin::LogQueue<100, 1000> log_queue;

	// Testa o overflow do length
	for (std::size_t i = 0; i < 100; i++) {
		const auto output = log_queue.push("1");

		EXPECT_EQ(output, LogQueuePushOutput::Ok);
	}

	auto output = log_queue.push("1");

	EXPECT_EQ(output, LogQueuePushOutput::LengthOverflow);

	log_queue.clear();

	// Testa o overflow do size de bytes

	output = log_queue.push(std::string(1024 * 1024, 'A'));

	EXPECT_EQ(output, LogQueuePushOutput::SizeOverflow);
}

TEST(KLogginLogQueue, TestsWhetherOnlyOneOfMultipleConcurrentCloseCallsClosesTheQueue) {
	LogQueue<1000, 10000> log_queue;

	constexpr std::size_t THREAD_COUNT = 8;

	std::array<bool, THREAD_COUNT> results;

	std::barrier sync(static_cast<std::ptrdiff_t>(THREAD_COUNT));

	std::array<std::thread, THREAD_COUNT> threads;

	for (std::size_t i = 0; i < THREAD_COUNT; i++) {
		threads[i] = std::thread([&, i] {
			sync.arrive_and_wait();
			results[i] = log_queue.close();
		});
	}

	for (auto &thread : threads) {
		thread.join();
	}

	const auto alreadyClosedCount = std::ranges::count(results, true);
	const auto newlyClosedCount   = std::ranges::count(results, false);

	EXPECT_EQ(alreadyClosedCount, 7);
	EXPECT_EQ(newlyClosedCount, 1);
}

TEST(KLogginLogQueue, TestsWhetherOnlyOneOfMultipleConcurrentPopCallsCanRetrieveTheValue) {
	LogQueue<100, 1000> log_queue;

	log_queue.push("123");
	constexpr std::size_t THREAD_COUNT = 8;

	std::array<std::optional<std::string>, THREAD_COUNT> results;

	std::barrier sync(static_cast<std::ptrdiff_t>(THREAD_COUNT));

	std::array<std::thread, THREAD_COUNT> threads;

	for (std::size_t i = 0; i < THREAD_COUNT; i++) {
		threads[i] = std::thread([&, i] {
			sync.arrive_and_wait();
			results[i] = log_queue.pop();
		});
	}

	for (auto &thread : threads) {
		thread.join();
	}

	const auto HasLog = std::ranges::count_if(results, [](const auto &result) {
		return result.has_value();
	});

	const auto HasNotLog = std::ranges::count_if(results, [](const auto &result) {
		return !result.has_value();
	});

	EXPECT_EQ(HasLog, 1);
	EXPECT_EQ(HasNotLog, 7);
}

TEST(KLogginLogQueue, TestsWhetherAwaitAndPopReturnsNulloptWhenTheQueueIsClosed) {
	LogQueue<100, 1000> log_queue;

	constexpr std::size_t THREAD_COUNT = 8;

	std::array<std::optional<std::string>, THREAD_COUNT> results;

	std::barrier sync(static_cast<std::ptrdiff_t>(THREAD_COUNT));

	std::array<std::thread, THREAD_COUNT> threads;

	for (std::size_t i = 0; i < THREAD_COUNT; i++) {
		threads[i] = std::thread([&, i] {
			sync.arrive_and_wait();
			results[i] = log_queue.await_and_pop();
		});
	}

	log_queue.close();

	for (auto &thread : threads) {
		thread.join();
	}

	const auto IsNullopt = std::ranges::count_if(results, [](const auto &result) {
		return !result.has_value();
	});

	EXPECT_EQ(IsNullopt, THREAD_COUNT);
}

TEST(KLogginLogQueue, TestsWhetherPushPreventsAddingElementsAfterTheQueueIsClosed) {
	LogQueue<100, 1000> log_queue;

	constexpr std::size_t THREAD_COUNT = 8;

	std::array<LogQueuePushOutput, THREAD_COUNT> results;

	std::barrier sync(static_cast<std::ptrdiff_t>(THREAD_COUNT));

	std::array<std::thread, THREAD_COUNT> threads;

	log_queue.close();

	for (std::size_t i = 0; i < THREAD_COUNT; i++) {
		threads[i] = std::thread([&, i] {
			sync.arrive_and_wait();
			results[i] = log_queue.push("ḯ");
		});
	}

	for (auto &thread : threads) {
		thread.join();
	}

	std::size_t queue_was_closed_output = 0;

	for (std::size_t i = 0; i < THREAD_COUNT; i++) {
		if (results[i] == LogQueuePushOutput::QueueWasClosed) {
			queue_was_closed_output++;
		}
	}

	EXPECT_EQ(queue_was_closed_output, THREAD_COUNT);
}
