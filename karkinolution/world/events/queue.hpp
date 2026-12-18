#pragma once

#include <cstddef>
#include <cstdint>
#include <deque>
#include <karkinolution/world/events/event.hpp>
#include <optional>
#include <vector>

namespace Karkinolution {
	namespace World {
		namespace Events {

			// Events queue is an event queue with its own rules, such as maximum size, removal of old elements
			// on overflow.
			// Invariant: A new event can never regress tick_that_happened.
			// Example
			// Death (tick 2)
			// push_back Death(tick 2) or push_back Death(tick 3) -> Allowed
			// push_back Death(tick 1) -> Forbidden
			// Exception: If the queue is empty, ignore this rule. The regression invariant must throw


			enum class QueuePushOutput : uint8_t {
				ADDED_AND_CLEANED, // Added, and deleted some old event(s)
				ADDED,             // Added
			};

			struct Entry {
					Event       event;
					std::size_t creation_number;
			};

			class EventsQueue {
				public:

					static std::size_t constexpr first_creation_number() {
						return 0;
					}

				private:

					std::size_t       entries_number = first_creation_number();
					std::deque<Entry> events;

					static constexpr std::size_t MAX_SIZE = 1000;

					// can only be null if the queue was just created. Every new event must update last_tick
					// here
					std::optional<int> last_tick_ = std::nullopt;


					static_assert(MAX_SIZE > 0);

					// clears the first n inserted events, returns whether it managed to delete up to n, or if the
					// queue became empty first
					bool clear_first(std::size_t n);

					bool is_on_overflow(std::size_t new_events_quantiy = 1) const;

					// checks if the tick of the new event to be added violates the non-regressing ticks invariant.
					// If the queue is empty, it should simply ignore it. If it regresses, it throws
					void throw_if_regresses(const Event &event) const;

					void throw_if_regresses(const std::vector<Event> &new_events) const;

					Entry make_entry(Event &&event);
					Entry make_entry(const Event &event);


				public:

					// tries to add, but if it overflows, deletes the oldest event in the queue. returns whether it
					// deleted
					QueuePushOutput push_back(Event &&event);

					// tries to add, but if it overflows, deletes the oldest event in the queue. returns whether it
					// deleted
					QueuePushOutput push_back(const Event &event);

					// tries to add, but if it overflows, deletes the N oldest events in the queue. returns whether it
					// deleted
					QueuePushOutput push_back(std::vector<Event> &&new_events);

					// tries to add, but if it overflows, deletes the N oldest events in the queue. returns whether it
					// deleted
					QueuePushOutput push_back(const std::vector<Event> &new_events);

					std::size_t size() const;

					std::size_t constexpr max_size() const {
						return MAX_SIZE;
					}

					bool empty() const;

					std::optional<int> last_tick() const;

					// returns the event, if the queue is empty returns null
					std::optional<Entry> pop_front();

					EventsQueue();
			};
		} // namespace Events
	} // namespace World
} // namespace Karkinolution
