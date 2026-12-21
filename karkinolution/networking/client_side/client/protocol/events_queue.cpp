#include <karkinolution/networking/client_side/client/protocol/events_queue.hpp>
#include <karkinolution/networking/frame/system/parser/parser.hpp>
#include <karkinolution/networking/frame/world/interpreters/event.hpp>
#include <karkinolution/networking/frame/world/parser/parser.hpp>

namespace Karkinolution::Networking::ClientSide::Protocol {
	Frames::World::Interpreters::Models::Events::Event
	EventsQueue::to_model(const std::vector<std::byte> &raw_event_frame) {
		const auto parsed_event = Frames::World::Parser::parse_event_frame(raw_event_frame);

		const auto sub_type = parsed_event.get_sub_type();
		if (sub_type == Frames::World::EventSubTypes::DeathEvent) {
			return Frames::World::Interpreters::DSI::Event::deserialize(
				Frames::World::Interpreters::Models::Events::Kind::DEATH,
				parsed_event.get_payload());
		}

		std::unreachable();
	}

	std::size_t EventsQueue::size() const {
		return events.size();
	}

	bool EventsQueue::empty() const {
		return events.empty();
	}

	void EventsQueue::push(const std::vector<std::byte> &raw_event_frame) {
		if (events.size() >= MAX_SIZE) {
			throw KShared::Errors::OverflowError{
				"WorldSession::EventsQueue::push called and exceeded the max size of the que. (Client-side)"};
		}

		events.push_back(to_model(raw_event_frame));
	}

	std::optional<Frames::World::Interpreters::Models::Events::Event> EventsQueue::pop() {
		if (events.empty()) {
			return std::nullopt;
		}

		auto event = events.front();
		events.pop_front();
		return event;
	}
} // namespace Karkinolution::Networking::ClientSide::Protocol