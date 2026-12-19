#pragma once
#include <cstdint>
#include <karkinolution/organism/entities/identity.hpp>
#include <karkinolution/world/events/kind.hpp>
#include <variant>

namespace Karkinolution::World::Events {


	class BaseEvent {
		private:

			int tick_that_happened_;

		protected:

			BaseEvent(int tick_that_happened);

		public:

			int tick_that_happened() const;
	};

	namespace DeathEvent {
		// Death can only happen for creature entities (for now)
		struct Death : public BaseEvent {
			public:

				Organisms::Entities::EntityId creature_id;

				Death(Organisms::Entities::EntityId id_, int tick_that_happened);
		};
	}; // namespace DeathEvent

	// Can be any existing event type. Generic.
	using GenericEvent = std::variant<DeathEvent::Death>;

	// Wrapper class around the generic event to make some accesses easier
	class Event {
		private:

			GenericEvent value_;

		public:

			Event(DeathEvent::Death &&event);
			Event(const DeathEvent::Death &event);
			Event(GenericEvent &&event);
			Event(const GenericEvent &event);

			const GenericEvent &value() const;

			Kind kind() const;
			bool kind_is(Kind compared_kind) const;
			int  tick_that_happened() const;
	};
} // namespace Karkinolution::World::Events
