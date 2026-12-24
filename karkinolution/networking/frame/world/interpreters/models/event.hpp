#pragma once

#include "shared/core/id.hpp"

#include <cstddef>
#include <karkinolution/world/events/kind.hpp>
#include <variant>

namespace Karkinolution {
	namespace Networking {
		namespace Frames::World::Interpreters {
			namespace Models {
				namespace Events {

					// The client-side Kind must use the world's Kind, but must not include the entire event header.

					using Kind = Karkinolution::World::Events::Kind;

					namespace DeathEvent {
						// The client-side death event does not enforce that only creatures can die; however, the
						// struct assumes that this invariant has already been preserved on the server-side.

						struct Death {
								KShared::Core::Id::BaseIdType id;
								int                           tick_that_happened;
						};
					} // namespace DeathEvent

					namespace AttackEvent {
						struct Attack {
								KShared::Core::Id::BaseIdType attacker_id;
								KShared::Core::Id::BaseIdType attacked_id;
								float                         effective_damage;
								int                           tick_that_happened;
						};
					} // namespace AttackEvent

					// GenericEvent represents any event (should mirror the intent of the world's event whenever
					// possible).
					using GenericEvent = std::variant<DeathEvent::Death, AttackEvent::Attack>;

					// Wrapper over the generic event type that standardizes/simplifies getters (should mirror the
					// intent of the world's Event whenever possible).
					class Event {
						private:

							GenericEvent value_;
							std::size_t  creation_number_;

						public:

							Event(DeathEvent::Death &&event, std::size_t creation_number);
							Event(AttackEvent::Attack &&event, std::size_t creation_number);
							Event(GenericEvent &&event, std::size_t creation_number);
							Event(const DeathEvent::Death &event, std::size_t creation_number);
							Event(const AttackEvent::Attack &event, std::size_t creation_number);
							Event(const GenericEvent &event, std::size_t creation_number);

							const GenericEvent &value() const;

							Kind        kind() const;
							bool        kind_is(Kind compared_kind) const;
							int         tick_that_happened() const;
							std::size_t creation_number() const;
					};


				} // namespace Events
			} // namespace Models
		} // namespace Frames::World::Interpreters
	} // namespace Networking
} // namespace Karkinolution
