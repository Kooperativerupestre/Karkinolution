#include "karkinolution/networking/client_side/client/protocol/events_queue.hpp"

#include "karkinolution/networking/client_side/error.hpp"
#include "karkinolution/networking/frame/world/contract.hpp"
#include "karkinolution/networking/frame/world/interpreters/event.hpp"
#include "karkinolution/networking/frame/world/interpreters/models/event.hpp"
#include "karkinolution/networking/frame/world/parser/parser.hpp"
#include "karkinolution/organism/entities/identity.hpp"
#include "karkinolution/world/events/event.hpp"
#include "shared/binary/byte_utils.hpp"
#include "shared/binary/serializer.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <latch>
#include <mutex>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

namespace {
	namespace ClientEvents = Karkinolution::Networking::Frames::World::Interpreters::Models::Events;
	namespace Protocol     = Karkinolution::Networking::ClientSide::Protocol;
	namespace WorldFrames  = Karkinolution::Networking::Frames::World;
	namespace WorldParser  = Karkinolution::Networking::Frames::World::Parser;
	namespace WorldEvents  = Karkinolution::World::Events;

	using Karkinolution::Networking::ClientSide::ClientError;

	std::vector<std::byte>
	make_death_event_frame(int tick, KShared::Core::Id::BaseIdType entity_id, std::size_t creation_number = 0) {
		const WorldEvents::DeathEvent::Death death_event(
			Karkinolution::Organisms::Entities::create_creature_id(entity_id),
			tick);
		const auto payload = EventSRI::serialize(death_event, creation_number);

		const auto declared_size = WorldParser::calculate_declared_size(
			static_cast<std::uint32_t>(payload.size()),
			WorldFrames::BinaryTypes::Event,
			WorldFrames::Detail::SubTypeVariant{WorldFrames::EventSubTypes::DeathEvent});

		std::vector<std::byte> raw_frame;
		KShared::Binary::Utils::append_bytes(raw_frame,
											 KShared::Binary::Serializer::Core::convert_4_bytes(declared_size));
		raw_frame.push_back(static_cast<std::byte>(WorldFrames::BinaryTypes::Event));
		raw_frame.push_back(static_cast<std::byte>(WorldFrames::EventSubTypes::DeathEvent));
		KShared::Binary::Utils::append_bytes(raw_frame, payload);
		return raw_frame;
	}
} // namespace

TEST(EventsQueueChannel, try_pop_returns_nullopt_when_empty_and_preserves_fifo_order) {
	auto [sender, receiver] = Protocol::make_event_channel();

	EXPECT_FALSE(receiver.try_pop().has_value());

	sender.push(make_death_event_frame(1, 10, 2));
	sender.push(make_death_event_frame(2, 20, 4));

	const auto first = receiver.try_pop();
	ASSERT_TRUE(first.has_value());
	EXPECT_EQ(first->creation_number(), 2);
	EXPECT_EQ(std::get<ClientEvents::DeathEvent::Death>(first->value()).id, 10);

	const auto second = receiver.try_pop();
	ASSERT_TRUE(second.has_value());
	EXPECT_EQ(second->creation_number(), 4);
	EXPECT_EQ(std::get<ClientEvents::DeathEvent::Death>(second->value()).id, 20);

	EXPECT_FALSE(receiver.try_pop().has_value());
}

TEST(EventsQueueChannel, push_beyond_max_size_throws_client_error) {
	auto [sender, receiver] = Protocol::make_event_channel();
	const auto frame        = make_death_event_frame(1, 1);

	for (std::size_t i = 0; i <= Protocol::EventSender::MAX_SIZE; ++i) {
		ASSERT_NO_THROW(sender.push(frame));
	}

	EXPECT_THROW(sender.push(frame), ClientError);
}

TEST(EventsQueueChannel, pop_n_for_returns_available_events_when_satisfied_or_on_timeout) {
	auto [sender, receiver] = Protocol::make_event_channel();

	const auto empty_batch = receiver.pop_n_for(2, std::chrono::milliseconds(5));
	EXPECT_TRUE(empty_batch.empty());

	sender.push(make_death_event_frame(10, 100));
	sender.push(make_death_event_frame(20, 200));
	sender.push(make_death_event_frame(30, 300));

	const auto full_batch = receiver.pop_n_for(2, std::chrono::milliseconds(50));
	ASSERT_EQ(full_batch.size(), 2);
	EXPECT_EQ(std::get<ClientEvents::DeathEvent::Death>(full_batch[0].value()).id, 100);
	EXPECT_EQ(std::get<ClientEvents::DeathEvent::Death>(full_batch[1].value()).id, 200);

	const auto partial_batch = receiver.pop_n_for(3, std::chrono::milliseconds(10));
	ASSERT_EQ(partial_batch.size(), 1);
	EXPECT_EQ(std::get<ClientEvents::DeathEvent::Death>(partial_batch[0].value()).id, 300);
}

TEST(EventsQueueChannel, pop_n_for_wakes_early_when_producer_pushes_enough_events) {
	auto [sender, receiver] = Protocol::make_event_channel();

	std::thread producer([s = std::move(sender)]() mutable {
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
		s.push(make_death_event_frame(5, 50));
		s.push(make_death_event_frame(6, 60));
	});

	const auto start   = std::chrono::steady_clock::now();
	const auto batch   = receiver.pop_n_for(2, std::chrono::milliseconds(2000));
	const auto elapsed = std::chrono::steady_clock::now() - start;
	producer.join();

	EXPECT_LT(elapsed, std::chrono::milliseconds(1000));
	ASSERT_EQ(batch.size(), 2);
	EXPECT_EQ(std::get<ClientEvents::DeathEvent::Death>(batch[0].value()).id, 50);
	EXPECT_EQ(std::get<ClientEvents::DeathEvent::Death>(batch[1].value()).id, 60);
}

TEST(EventsQueueChannel, eight_threads_pushing_at_capacity_boundary_allows_only_one) {
	auto [sender, receiver] = Protocol::make_event_channel();
	const auto frame        = make_death_event_frame(1, 1);

	for (std::size_t i = 0; i < Protocol::EventSender::MAX_SIZE; ++i) {
		ASSERT_NO_THROW(sender.push(frame));
	}

	constexpr int            num_threads = 8;
	std::latch               start_gate(num_threads);
	std::atomic<int>         success_count{0};
	std::atomic<int>         error_count{0};
	std::vector<std::thread> threads;
	threads.reserve(num_threads);

	for (int i = 0; i < num_threads; ++i) {
		threads.emplace_back([&] {
			start_gate.arrive_and_wait();
			try {
				sender.push(frame);
				success_count.fetch_add(1);
			} catch (const ClientError &) {
				error_count.fetch_add(1);
			}
		});
	}

	for (auto &t : threads) {
		t.join();
	}

	EXPECT_EQ(success_count.load(), 1);
	EXPECT_EQ(error_count.load(), 7);
}

TEST(EventsQueueChannel, eight_threads_popping_once_from_two_events_gives_two_successes_and_six_empty) {
	auto [sender, receiver] = Protocol::make_event_channel();
	sender.push(make_death_event_frame(1, 101));
	sender.push(make_death_event_frame(2, 202));

	constexpr int                              num_threads = 8;
	std::latch                                 start_gate(num_threads);
	std::atomic<int>                           popped_count{0};
	std::atomic<int>                           empty_count{0};
	std::mutex                                 ids_mutex;
	std::vector<KShared::Core::Id::BaseIdType> popped_ids;
	std::vector<std::thread>                   threads;
	threads.reserve(num_threads);

	for (int i = 0; i < num_threads; ++i) {
		threads.emplace_back([&] {
			start_gate.arrive_and_wait();
			if (const auto event = receiver.try_pop()) {
				popped_count.fetch_add(1);
				std::lock_guard lock(ids_mutex);
				popped_ids.push_back(std::get<ClientEvents::DeathEvent::Death>(event->value()).id);
			} else {
				empty_count.fetch_add(1);
			}
		});
	}

	for (auto &t : threads) {
		t.join();
	}

	EXPECT_EQ(popped_count.load(), 2);
	EXPECT_EQ(empty_count.load(), 6);
	EXPECT_FALSE(receiver.try_pop().has_value());

	std::sort(popped_ids.begin(), popped_ids.end());
	ASSERT_EQ(popped_ids.size(), 2);
	EXPECT_EQ(popped_ids[0], 101);
	EXPECT_EQ(popped_ids[1], 202);
}

TEST(EventsQueueChannel, eight_threads_concurrent_producers_and_consumers_preserve_all_events) {
	auto [sender, receiver]         = Protocol::make_event_channel();
	constexpr int num_producers     = 4;
	constexpr int num_consumers     = 4;
	constexpr int events_per_thread = 200;
	constexpr int total_events      = num_producers * events_per_thread;

	std::latch                                 start_gate(num_producers + num_consumers);
	std::atomic<int>                           consumed_count{0};
	std::mutex                                 ids_mutex;
	std::vector<KShared::Core::Id::BaseIdType> consumed_ids;
	consumed_ids.reserve(total_events);

	std::vector<std::thread> threads;
	threads.reserve(num_producers + num_consumers);

	for (int p = 0; p < num_producers; ++p) {
		threads.emplace_back([&, p] {
			start_gate.arrive_and_wait();
			for (int i = 0; i < events_per_thread; ++i) {
				const auto id = static_cast<KShared::Core::Id::BaseIdType>(p * events_per_thread + i + 1);
				sender.push(make_death_event_frame(i, id));
			}
		});
	}

	for (int c = 0; c < num_consumers; ++c) {
		threads.emplace_back([&] {
			start_gate.arrive_and_wait();
			while (consumed_count.load() < total_events) {
				if (const auto event = receiver.try_pop()) {
					const auto id = std::get<ClientEvents::DeathEvent::Death>(event->value()).id;
					{
						std::lock_guard lock(ids_mutex);
						consumed_ids.push_back(id);
					}
					consumed_count.fetch_add(1);
				} else {
					std::this_thread::yield();
				}
			}
		});
	}

	for (auto &t : threads) {
		t.join();
	}

	EXPECT_EQ(consumed_count.load(), total_events);
	EXPECT_FALSE(receiver.try_pop().has_value());

	std::sort(consumed_ids.begin(), consumed_ids.end());
	ASSERT_EQ(consumed_ids.size(), total_events);
	for (int i = 0; i < total_events; ++i) {
		EXPECT_EQ(consumed_ids[i], static_cast<KShared::Core::Id::BaseIdType>(i + 1));
	}
}
