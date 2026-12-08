#include "shared/ownership/unique_gift.hpp"

#include <atomic>
#include <barrier>
#include <chrono>
#include <gtest/gtest.h>
#include <latch>
#include <memory>
#include <optional>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include <vector>

using KShared::Ownership::BadGiftAccess;
using KShared::Ownership::GiftLease;
using KShared::Ownership::UniqueGift;

using namespace std::chrono_literals;

static_assert(!std::is_copy_constructible_v<UniqueGift<int>>);
static_assert(!std::is_copy_assignable_v<UniqueGift<int>>);
static_assert(!std::is_copy_constructible_v<KShared::Ownership::GiftLease<int>>);
static_assert(!std::is_copy_assignable_v<KShared::Ownership::GiftLease<int>>);

// Verifies that a second immediate take fails while the first lease is active.
TEST(UniqueGiftTest, TakingAnAlreadyTakenGiftThrows) {
	UniqueGift<int> gift{42};
	const auto      lease = gift.take();

	EXPECT_TRUE(gift.was_taken());
	EXPECT_THROW(gift.take(), BadGiftAccess);
}

// Verifies that lease destruction returns the value and preserves its mutation.
TEST(UniqueGiftTest, DestroyingAGiftLeaseMakesTheValueAvailableAgain) {
	UniqueGift<int> gift{42};

	{
		auto lease  = gift.take();
		lease.get() = 84;
		EXPECT_TRUE(gift.was_taken());
	}

	EXPECT_FALSE(gift.was_taken());
	auto returned_lease = gift.take();
	EXPECT_EQ(returned_lease.get(), 84);
}

// Verifies that explicit release succeeds once and invalidates the lease.
TEST(UniqueGiftTest, GiftLeaseCanBeGivenBackExplicitly) {
	UniqueGift<int> gift{42};
	auto            lease = gift.take();

	EXPECT_TRUE(lease.release());
	EXPECT_FALSE(lease.release());

	EXPECT_FALSE(gift.was_taken());
	EXPECT_THROW(lease.get(), BadGiftAccess);
}

// Verifies that accessing a lease after it has been returned throws.
TEST(UniqueGiftTest, GiftLeaseGetThrowsAfterTheValueWasGivenBack) {
	UniqueGift<int> gift{42};
	auto            lease = gift.take();
	lease.release();

	EXPECT_THROW(static_cast<const KShared::Ownership::GiftLease<int> &>(lease).get(), BadGiftAccess);
}

// Verifies exclusive repeated acquisition under contention and checks the observable state while leased.
TEST(UniqueGiftConcurrencyTest, RepeatedContentionKeepsEveryLeaseExclusive) {
	constexpr int worker_count = 12;
	constexpr int iterations   = 1000;

	UniqueGift<int>          gift{0};
	std::barrier             start{worker_count};
	std::atomic<int>         active_leases{0};
	std::atomic<int>         overlapping_leases{0};
	std::atomic<int>         failed_acquisitions{0};
	std::atomic<int>         invalid_states{0};
	std::vector<std::thread> workers;
	workers.reserve(worker_count);

	for (int worker = 0; worker < worker_count; ++worker) {
		workers.emplace_back([&] {
			start.arrive_and_wait();

			for (int iteration = 0; iteration < iterations; ++iteration) {
				auto lease = gift.await_and_take(10s);
				if (!lease) {
					failed_acquisitions.fetch_add(1, std::memory_order_relaxed);
					continue;
				}

				if (active_leases.fetch_add(1, std::memory_order_relaxed) != 0) {
					overlapping_leases.fetch_add(1, std::memory_order_relaxed);
				}
				if (!gift.was_taken() || gift.is_available() || gift.is_takeable()) {
					invalid_states.fetch_add(1, std::memory_order_relaxed);
				}

				++lease->get();
				if ((iteration % 32) == 0) {
					std::this_thread::yield();
				}
				active_leases.fetch_sub(1, std::memory_order_relaxed);
				lease->release();
			}
		});
	}

	for (auto &worker : workers) {
		worker.join();
	}

	EXPECT_EQ(failed_acquisitions.load(), 0);
	EXPECT_EQ(overlapping_leases.load(), 0);
	EXPECT_EQ(invalid_states.load(), 0);
	EXPECT_EQ(active_leases.load(), 0);
	EXPECT_TRUE(gift.is_available());
	EXPECT_EQ(gift.take().get(), worker_count * iterations);
}

// Verifies seven concurrent takes race with close and extract, with only one state transition winning.
TEST(UniqueGiftConcurrencyTest, TakeCloseAndExtractRaceForOneStateTransition) {
	constexpr int round_count       = 128;
	constexpr int take_count        = 7;
	constexpr int participant_count = take_count + 2;

	std::vector<std::unique_ptr<UniqueGift<int>>> gifts;
	gifts.reserve(round_count);
	for (int round = 0; round < round_count; ++round) {
		gifts.push_back(std::make_unique<UniqueGift<int>>(int{round}));
	}

	std::vector<std::vector<int>> take_succeeded(round_count, std::vector<int>(take_count));
	std::vector<int>              close_succeeded(round_count);
	std::vector<int>              extract_succeeded(round_count);
	std::vector<int>              extracted_values(round_count, -1);
	std::barrier                  start{participant_count};
	std::barrier                  attempts_finished{participant_count};
	std::barrier                  round_finished{participant_count};
	std::atomic<bool>             stop_observer{false};
	std::atomic<unsigned int>     observations{0};
	std::latch                    observer_ready{1};

	std::thread observer{[&] {
		observer_ready.count_down();
		do {
			const auto  index = observations.fetch_add(1, std::memory_order_relaxed) % round_count;
			const auto &gift  = *gifts[index];
			(void)gift.is_available();
			(void)gift.was_taken();
			(void)gift.was_extracted();
			(void)gift.is_takeable();
		} while (!stop_observer.load(std::memory_order_acquire));
	}};
	observer_ready.wait();

	std::vector<std::thread> takers;
	takers.reserve(take_count);
	for (int taker_index = 0; taker_index < take_count; ++taker_index) {
		takers.emplace_back([&, taker_index] {
			for (int round = 0; round < round_count; ++round) {
				std::optional<KShared::Ownership::GiftLease<int>> lease;
				start.arrive_and_wait();
				try {
					lease.emplace(gifts[round]->take());
					take_succeeded[round][taker_index] = 1;
				} catch (const BadGiftAccess &) {
					take_succeeded[round][taker_index] = 0;
				}
				attempts_finished.arrive_and_wait();
				lease.reset();
				round_finished.arrive_and_wait();
			}
		});
	}

	std::thread closer{[&] {
		for (int round = 0; round < round_count; ++round) {
			start.arrive_and_wait();
			close_succeeded[round] = gifts[round]->close() ? 1 : 0;
			attempts_finished.arrive_and_wait();
			round_finished.arrive_and_wait();
		}
	}};

	std::thread extractor{[&] {
		for (int round = 0; round < round_count; ++round) {
			start.arrive_and_wait();
			try {
				extracted_values[round]  = gifts[round]->extract();
				extract_succeeded[round] = 1;
			} catch (const BadGiftAccess &) {
				extract_succeeded[round] = 0;
			}
			attempts_finished.arrive_and_wait();
			round_finished.arrive_and_wait();
		}
	}};

	for (auto &taker : takers) {
		taker.join();
	}
	closer.join();
	extractor.join();
	stop_observer.store(true, std::memory_order_release);
	observer.join();

	EXPECT_GT(observations.load(), 0U);
	for (int round = 0; round < round_count; ++round) {
		int successful_takes = 0;
		for (const int take_result : take_succeeded[round]) {
			successful_takes += take_result;
		}
		EXPECT_EQ(successful_takes + close_succeeded[round] + extract_succeeded[round], 1) << "round " << round;

		if (successful_takes != 0) {
			EXPECT_EQ(successful_takes, 1);
			EXPECT_TRUE(gifts[round]->is_available());
		} else if (extract_succeeded[round]) {
			EXPECT_EQ(extracted_values[round], round);
			EXPECT_TRUE(gifts[round]->was_extracted());
			EXPECT_FALSE(gifts[round]->await_and_take(0s).has_value());
		} else {
			EXPECT_FALSE(gifts[round]->is_available());
			EXPECT_FALSE(gifts[round]->was_taken());
			EXPECT_FALSE(gifts[round]->was_extracted());
			EXPECT_FALSE(gifts[round]->await_and_take(0s).has_value());
		}
	}
}

// Verifies a timed-out wait leaves the active lease intact and a later release wakes a waiter.
TEST(UniqueGiftConcurrencyTest, AwaitTimesOutWhileTakenAndWakesAfterRelease) {
	UniqueGift<int> gift{42};
	auto            first_lease = gift.take();

	EXPECT_FALSE(gift.await_and_take(1s).has_value());
	EXPECT_TRUE(gift.was_taken());

	std::latch  started{1};
	int         received_value = -1;
	std::thread waiter{[&] {
		started.count_down();
		auto lease = gift.await_and_take(2s);
		if (lease) {
			received_value = lease->get();
		}
	}};

	started.wait();
	EXPECT_TRUE(first_lease.release());
	EXPECT_FALSE(first_lease.release());
	waiter.join();

	EXPECT_EQ(received_value, 42);
	EXPECT_TRUE(gift.is_available());
}

// Verifies await_and_take, take, extract, and close reject invalid operations on terminal states.
TEST(UniqueGiftConcurrencyTest, AwaitAndTakeRejectsClosedAndExtractedGifts) {
	UniqueGift<int> closed_gift{7};
	ASSERT_TRUE(closed_gift.close());
	EXPECT_FALSE(closed_gift.await_and_take(0s).has_value());
	EXPECT_THROW(closed_gift.take(), BadGiftAccess);
	EXPECT_THROW(closed_gift.extract(), BadGiftAccess);

	UniqueGift<int> extracted_gift{9};
	EXPECT_EQ(extracted_gift.extract(), 9);
	EXPECT_TRUE(extracted_gift.was_extracted());
	EXPECT_FALSE(extracted_gift.await_and_take(0s).has_value());
	EXPECT_THROW(extracted_gift.take(), BadGiftAccess);
	EXPECT_FALSE(extracted_gift.close());
}

// Verifies a throwing move during extract marks the gift valueless and prevents later acquisitions.
TEST(UniqueGiftTest, ExtractMoveFailureLeavesGiftValuelessAndUnusable) {
	struct ThrowOnMove {
			bool throw_on_move = false;

			ThrowOnMove() = default;

			ThrowOnMove(ThrowOnMove &&other)
				: throw_on_move(other.throw_on_move) {
				if (other.throw_on_move) {
					throw std::runtime_error("move construction failed");
				}
			}
	};

	UniqueGift<ThrowOnMove> gift{ThrowOnMove{}};
	{
		auto lease                = gift.take();
		lease.get().throw_on_move = true;
	}

	EXPECT_THROW(gift.extract(), std::runtime_error);
	EXPECT_TRUE(gift.is_valueless_by_move_exception());
	EXPECT_TRUE(gift.is_unusable());
	EXPECT_FALSE(gift.is_available());
	EXPECT_FALSE(gift.was_taken());
	EXPECT_FALSE(gift.was_extracted());
	EXPECT_FALSE(gift.is_takeable());
	EXPECT_FALSE(gift.await_and_take(0s).has_value());
	EXPECT_THROW(gift.take(), BadGiftAccess);
	EXPECT_THROW(gift.extract(), BadGiftAccess);
	EXPECT_FALSE(gift.close());
}
