#pragma once
#include <cstddef>
#include <deque>
#include <karkinolution/networking/frame/world/interpreters/models/event.hpp>
#include <optional>
#include <vector>

namespace Karkinolution::Networking::ClientSide::Protocol {
	// EventsQueue is essentially a bounded queue that converts raw events into the model representation upon insertion.
	// Its interface is intentionally kept minimal, exposing only what is necessary.
	class EventsQueue {
		private:

			std::deque<Frames::World::Interpreters::Models::Events::Event> events;
			inline static std::size_t constexpr MAX_SIZE = 999;

			Frames::World::Interpreters::Models::Events::Event to_model(const std::vector<std::byte> &raw_event_frame);

		public:

			std::size_t size() const;

			constexpr std::size_t max_size() const {
				return MAX_SIZE;
			}

			bool empty() const;

			void push(const std::vector<std::byte> &raw_event_frame);

			std::optional<Frames::World::Interpreters::Models::Events::Event> pop();
	};

} // namespace Karkinolution::Networking::ClientSide::Protocol