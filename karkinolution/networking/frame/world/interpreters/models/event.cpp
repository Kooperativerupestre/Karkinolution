#include "karkinolution/networking/frame/world/interpreters/models/event.hpp"

#include <utility>
#include <variant>

namespace Karkinolution::Networking::Frames::World::Interpreters::Models::Events {

	Event::Event(DeathEvent::Death &&event)
		: value_(std::move(event)) {}

	Event::Event(GenericEvent &&event)
		: value_(std::move(event)) {}

	Event::Event(const DeathEvent::Death &event)
		: value_(event) {}

	Event::Event(const GenericEvent &event)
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
		if (kind_is(Kind::DEATH)) {
			return std::get<DeathEvent::Death>(value_).tick_that_happened;
		}
		std::unreachable();
	}

} // namespace Karkinolution::Networking::Frames::World::Interpreters::Models::Events
