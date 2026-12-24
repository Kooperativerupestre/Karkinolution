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

	namespace AttackEvent {
		Attack::Attack(Organisms::Entities::EntityId attacker_id_,
					   Organisms::Entities::EntityId attacked_id_,
					   float                         effective_damage_,
					   int                           tick_that_happened)
			: attacker_id(attacker_id_)
			, attacked_id(attacked_id_)
			, effective_damage(effective_damage_)
			, BaseEvent(tick_that_happened) {
			assert(attacker_id.type == Organisms::Entities::EntityTypes::CREATURE);
			assert(attacked_id.type == Organisms::Entities::EntityTypes::CREATURE);
			assert(effective_damage >= 0.0f);
		}
	} // namespace AttackEvent

	Event::Event(GenericEvent &&event)
		: value_(std::move(event)) {}

	Event::Event(const GenericEvent &event)
		: value_(event) {}

	Event::Event(DeathEvent::Death &&event)
		: value_(std::move(event)) {}

	Event::Event(AttackEvent::Attack &&event)
		: value_(std::move(event)) {}

	Event::Event(const DeathEvent::Death &event)
		: value_(event) {}

	Event::Event(const AttackEvent::Attack &event)
		: value_(event) {}

	const GenericEvent &Event::value() const {
		return value_;
	}

	Kind Event::kind() const {
		if (std::holds_alternative<DeathEvent::Death>(value_)) {
			return Kind::DEATH;
		}
		if (std::holds_alternative<AttackEvent::Attack>(value_)) {
			return Kind::ATTACK;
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
		if (std::holds_alternative<AttackEvent::Attack>(value_)) {
			return std::get<AttackEvent::Attack>(value_).tick_that_happened();
		}
		std::unreachable();
	}
} // namespace Karkinolution::World::Events
