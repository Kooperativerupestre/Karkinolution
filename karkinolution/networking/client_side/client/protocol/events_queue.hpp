#pragma once

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <karkinolution/networking/frame/world/interpreters/models/event.hpp>
#include <memory>
#include <mutex>
#include <optional>
#include <utility>
#include <vector>

namespace Karkinolution::Networking::ClientSide::Protocol {
	// EventsQueue is essentially a bounded queue that converts raw events into the model representation upon insertion.
	// Its interface is intentionally kept minimal, exposing only what is necessary.
	using Event = Frames::World::Interpreters::Models::Events::Event;

	// Events are based on a two-ended channel. The write end should be restricted to client-side SimulationSessions.
	// The read end is for the event consumer, usually the app.


	namespace _detail {
		struct EventState {
				std::mutex              m;
				std::condition_variable cv;
				std::deque<Event>       q;
		};
	} // namespace _detail

	class EventSender {
		private:

			Event to_model(const std::vector<std::byte> &raw_event_frame);

		public:

			static constexpr std::size_t MAX_SIZE = 999;

			void push(const std::vector<std::byte> &raw_event);

			EventSender(const EventSender &) = delete;

			EventSender &operator=(const EventSender &) = delete;

			EventSender(EventSender &&) noexcept            = default;
			EventSender &operator=(EventSender &&) noexcept = default;

		private:

			explicit EventSender(std::shared_ptr<_detail::EventState> s)
				: s_(std::move(s)) {}

			std::shared_ptr<_detail::EventState>               s_;
			friend std::pair<EventSender, class EventReceiver> make_event_channel();
	};

	class EventReceiver {
		public:

			std::vector<Event>   pop_n_for(std::size_t n, std::chrono::milliseconds timeout);
			std::optional<Event> try_pop();

			EventReceiver(const EventReceiver &)            = delete;
			EventReceiver &operator=(const EventReceiver &) = delete;

			EventReceiver(EventReceiver &&) noexcept            = default;
			EventReceiver &operator=(EventReceiver &&) noexcept = default;

		private:

			explicit EventReceiver(std::shared_ptr<_detail::EventState> s)
				: s_(std::move(s)) {}

			std::shared_ptr<_detail::EventState>         s_;
			friend std::pair<EventSender, EventReceiver> make_event_channel();
	};

	std::pair<EventSender, EventReceiver> make_event_channel();
} // namespace Karkinolution::Networking::ClientSide::Protocol