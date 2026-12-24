#include "karkinolution/networking/client_side/client/protocol/events_queue.hpp"

#include "karkinolution/networking/client_side/error.hpp"

#include <karkinolution/networking/frame/world/interpreters/event.hpp>
#include <karkinolution/networking/frame/world/parser/parser.hpp>
#include <mutex>
#include <utility>

namespace Karkinolution::Networking::ClientSide::Protocol {
	Event EventSender::to_model(const std::vector<std::byte> &raw_event_frame) {
		const auto parsed_event = Frames::World::Parser::parse_event_frame(raw_event_frame);

		const auto sub_type = parsed_event.get_sub_type();
		if (sub_type == Frames::World::EventSubTypes::DeathEvent) {
			return Frames::World::Interpreters::DSI::Event::deserialize(
				Frames::World::Interpreters::Models::Events::Kind::DEATH,
				parsed_event.get_payload());
		}
		if (sub_type == Frames::World::EventSubTypes::AttackEvent) {
			return Frames::World::Interpreters::DSI::Event::deserialize(
				Frames::World::Interpreters::Models::Events::Kind::ATTACK,
				parsed_event.get_payload());
		}

		std::unreachable();
	}

	void EventSender::push(const std::vector<std::byte> &raw_event) {
		{
			std::lock_guard lock(s_->m);

			if (s_->q.size() > MAX_SIZE) {
				throw ClientError{"EventsQueue of client-side "};
			}
			s_->q.push_back(std::move(to_model(raw_event)));
		}
		s_->cv.notify_one();
	}

	std::optional<Event> EventReceiver::try_pop() {
		std::lock_guard lock{s_->m};

		if (s_->q.empty()) {
			return std::nullopt;
		}

		auto event = s_->q.front();
		s_->q.pop_front();
		return event;
	}

	std::vector<Event> EventReceiver::pop_n_for(std::size_t n, std::chrono::milliseconds timeout) {
		std::unique_lock lock(s_->m);
		s_->cv.wait_for(lock, timeout, [&] {
			return s_->q.size() >= n;
		});
		std::vector<Event> out;
		while (!s_->q.empty() && out.size() < n) {
			out.push_back(std::move(s_->q.front()));
			s_->q.pop_front();
		}
		return out;
	}

	std::pair<EventSender, EventReceiver> make_event_channel() {
		auto s = std::make_shared<_detail::EventState>();
		return {EventSender{s}, EventReceiver{s}};
	}
} // namespace Karkinolution::Networking::ClientSide::Protocol
