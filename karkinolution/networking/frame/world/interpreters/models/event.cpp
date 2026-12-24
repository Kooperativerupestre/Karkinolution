#include "karkinolution/networking/frame/world/interpreters/models/event.hpp"

#include <utility>
#include <variant>

namespace Karkinolution::Networking::Frames::World::Interpreters::Models::Events {

	Event::Event(DeathEvent::Death &&event, std::size_t creation_number)
		: value_(std::move(event))
		, creation_number_(creation_number) {}

	Event::Event(AttackEvent::Attack &&event, std::size_t creation_number)
		: value_(std::move(event))
		, creation_number_(creation_number) {}

	Event::Event(GenericEvent &&event, std::size_t creation_number)
		: value_(std::move(event))
		, creation_number_(creation_number) {}

	Event::Event(const DeathEvent::Death &event, std::size_t creation_number)
		: value_(event)
		, creation_number_(creation_number) {}

	Event::Event(const AttackEvent::Attack &event, std::size_t creation_number)
		: value_(event)
		, creation_number_(creation_number) {}

	Event::Event(const GenericEvent &event, std::size_t creation_number)
		: value_(event)
		, creation_number_(creation_number) {}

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
		if (kind_is(Kind::DEATH)) {
			return std::get<DeathEvent::Death>(value_).tick_that_happened;
		}
		if (kind_is(Kind::ATTACK)) {
			return std::get<AttackEvent::Attack>(value_).tick_that_happened;
		}
		std::unreachable();
	}

	std::size_t Event::creation_number() const {
		return creation_number_;
	}

} // namespace Karkinolution::Networking::Frames::World::Interpreters::Models::Events
