#include "shared/core/error.hpp"

#include <cassert>
#include <cstddef>
#include <format>
#include <karkinolution/world/events/queue.hpp>
#include <utility>

namespace Karkinolution::World::Events {
	bool EventsQueue::clear_first(std::size_t n) {
		for (std::size_t i = 0; i < n; i++) {
			if (events.empty()) {
				return false;
			}

			events.pop_front();
		}
		return true;
	}

	bool EventsQueue::is_on_overflow(std::size_t new_events_quantiy) const {
		assert(new_events_quantiy <= MAX_SIZE && "The number of new events must not be greater than max size");
		return events.size() + new_events_quantiy > MAX_SIZE;
	}

	void EventsQueue::throw_if_regresses(const Event &event) const {
		if (!last_tick_) {
			return;
		}

		if (last_tick_ > event.tick_that_happened()) {
			throw KShared::Errors::SimulationError{
				std::format("Tried to push back a event that regresses the tick on a EventsQueue")};
		}
	}

	void EventsQueue::throw_if_regresses(const std::vector<Event> &new_events) const {
		assert(!new_events.empty());
		if (!events.empty()) {
			throw_if_regresses(new_events[0]);
		}

		if (new_events.size() == 1) {
			return;
		}


		int last_tick = new_events[0].tick_that_happened();

		for (std::size_t i = 1; i < new_events.size(); i++) {
			if (new_events[i].tick_that_happened() < last_tick) {
				throw KShared::Errors::SimulationError{
					std::format("Tried to push back a event that regresses the tick on a EventsQueue")};
			}

			last_tick = new_events[i].tick_that_happened();
		}
		return;
	}

	Entry EventsQueue::make_entry(Event &&event) {
		Entry entry{.event = std::move(event), .creation_number = entries_number};
		entries_number++;
		return entry;
	}

	Entry EventsQueue::make_entry(const Event &event) {
		Entry entry{.event = event, .creation_number = entries_number};
		entries_number++;
		return entry;
	}

	QueuePushOutput EventsQueue::push_back(Event &&event) {
		throw_if_regresses(event);
		last_tick_ = event.tick_that_happened();
		if (is_on_overflow()) {
			clear_first(1);
			events.push_back(make_entry(std::move(event)));

			return QueuePushOutput::ADDED_AND_CLEANED;
		}

		events.push_back(make_entry(std::move(event)));
		return QueuePushOutput::ADDED;
	}

	QueuePushOutput EventsQueue::push_back(const Event &event) {
		throw_if_regresses(event);
		last_tick_ = event.tick_that_happened();
		if (is_on_overflow()) {
			clear_first(1);
			events.push_back(make_entry(event));
			return QueuePushOutput::ADDED_AND_CLEANED;
		}

		events.push_back(make_entry(event));
		return QueuePushOutput::ADDED;
	}

	QueuePushOutput EventsQueue::push_back(std::vector<Event> &&new_events) {
		throw_if_regresses(new_events);
		last_tick_ = new_events.back().tick_that_happened();
		if (is_on_overflow(new_events.size())) {
			clear_first(new_events.size());
			for (std::size_t i = 0; i < new_events.size(); i++) {
				events.push_back(make_entry(std::move(new_events[i])));
			}
			return QueuePushOutput::ADDED_AND_CLEANED;
		}

		for (std::size_t i = 0; i < new_events.size(); i++) {
			events.push_back(make_entry(std::move(new_events[i])));
		}
		return QueuePushOutput::ADDED;
	}

	QueuePushOutput EventsQueue::push_back(const std::vector<Event> &new_events) {
		throw_if_regresses(new_events);
		last_tick_ = new_events.back().tick_that_happened();
		if (is_on_overflow(new_events.size())) {
			clear_first(new_events.size());

			for (std::size_t i = 0; i < new_events.size(); i++) {
				events.push_back(make_entry(new_events[i]));
			}
			return QueuePushOutput::ADDED_AND_CLEANED;
		}
		for (std::size_t i = 0; i < new_events.size(); i++) {
			events.push_back(make_entry(new_events[i]));
		}
		return QueuePushOutput::ADDED;
	}

	std::size_t EventsQueue::size() const {
		return events.size();
	}

	bool EventsQueue::empty() const {
		return events.empty();
	}

	std::optional<int> EventsQueue::last_tick() const {
		return last_tick_;
	}

	std::optional<Entry> EventsQueue::pop_front() {
		if (events.empty()) {
			return std::nullopt;
		}
		auto event = std::move(events.front());
		events.pop_front();
		return event;
	}

	EventsQueue::EventsQueue() {}
} // namespace Karkinolution::World::Events
