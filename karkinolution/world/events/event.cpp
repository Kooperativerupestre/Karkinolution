#include <cassert>
#include <karkinolution/world/events/event.hpp>
#include <utility>

namespace Karkinolution::World::Events {
	BaseEvent::BaseEvent(int tick_that_happened)
		: tick_that_happened_(tick_that_happened) {}

	int BaseEvent::tick_that_happened() const {
		return tick_that_happened_;
	}

	namespace DeathEvent {
		Death::Death(Organisms::Entities::EntityId id_, int tick_that_happened)
			: creature_id(id_)
			, BaseEvent(tick_that_happened) {
			assert(creature_id.type == Organisms::Entities::EntityTypes::CREATURE);
		}
	} // namespace DeathEvent

	Event::Event(GenericEvent &&event)
		: value_(std::move(event)) {}

	Event::Event(const GenericEvent &event)
		: value_(event) {}

	Event::Event(DeathEvent::Death &&event)
		: value_(std::move(event)) {}

	Event::Event(const DeathEvent::Death &event)
		: value_(event) {}

	const GenericEvent &Event::value() const {
		return value_;
	}

	Kind Event::kind() const {
		if (std::holds_alternative<DeathEvent::Death>(value_)) {
			return Kind::DEATH;
		}
		std::unreachable();
	}

	bool Event::kind_is(Kind compared_kind) const {
		return kind() == compared_kind;
	}

	int Event::tick_that_happened() const {
		if (std::holds_alternative<DeathEvent::Death>(value_)) {
			return std::get<DeathEvent::Death>(value_).tick_that_happened();
		}
		std::unreachable();
	}
} // namespace Karkinolution::World::Events
