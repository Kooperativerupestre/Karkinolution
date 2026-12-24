#pragma once

#include "karkinolution/organism/entities/creature/creature.hpp"
#include "karkinolution/organism/entities/entities.hpp"
#include "karkinolution/organism/entities/identity.hpp"
#include "karkinolution/organism/nature/identity.hpp"
#include "karkinolution/organism/nature/natures.hpp"
#include "karkinolution/terrain/natures_map.hpp"
#include "karkinolution/world/events/event.hpp"
#include "karkinolution/world/events/queue.hpp"
#include "shared/math/physic/vec/model.hpp"
#include "shared/math/units.hpp"

#include <functional>
#include <karkinolution/terrain/entity_map.hpp>
#include <karkinolution/terrain/natures_map.hpp>
#include <karkinolution/terrain/terrain.hpp>
#include <karkinolution/world/id.hpp>
#include <karkinolution/world/preset.hpp>
#include <optional>
#include <shared/core/id.hpp>
#include <shared/functional/k_random.hpp>

namespace Karkinolution::Testing::Brokers::World {
	class Access;
} // namespace Karkinolution::Testing::Brokers::World

namespace Karkinolution {
	namespace World {


		class World {
				// Note: Friend class for testing purposes, enabling test suites to inspect
				// internal components and verify invariant enforcement and atomicity.
				friend class Karkinolution::Testing::Brokers::World::Access;

			private:

				// World ownership enables explicit pseudo-random engine injection and keeps simulation randomness out
				// of mutable global state.
				KShared::Functional::KRandom::RandomEngineGenerator random_engine_;

				Karkinolution::Terrain::EntityMap                    entity_map_;
				Karkinolution::Organisms::Entities::EntitiesRegistry entities_registry_;
				Karkinolution::Terrain::NaturesMap                   natures_;
				Karkinolution::Terrain::Territory                    territory_;
				int                                                  time_ = 0;
				Events::EventsQueue                                  events_queue_;
				// Identity stays globally generated so equal simulation seeds still produce distinct worlds.
				WorldId id_;

				Events::DeathEvent::Death make_death_event(Organisms::Entities::EntityId id) const;

				std::optional<std::function<void()>> on_event_push_callback_ = std::nullopt;

			public:

				bool has_event_push_callback() const {
					return on_event_push_callback_.has_value();
				}

				// Only sets the callback if it was previously empty; if one was already set, does nothing and returns
				// false.
				bool on_event_push_do(std::function<void()> callback) {
					if (on_event_push_callback_.has_value()) {
						return false;
					}
					on_event_push_callback_.emplace(callback);
					return true;
				}

				// Returns whether it actually reset (if there was no callback, it did not reset).
				bool on_event_push_do_nothing() {
					if (!on_event_push_callback_.has_value()) {
						return false;
					}

					on_event_push_callback_.reset();
					return true;
				}

				const Karkinolution::Terrain::EntityMap                    &entity_map() const;
				const Karkinolution::Organisms::Entities::EntitiesRegistry &entities_registry() const;
				const Karkinolution::Terrain::NaturesMap                   &natures() const;
				const Karkinolution::Terrain::Territory                    &territory() const;
				Karkinolution::Terrain::Territory                          &territory();
				KShared::Core::Id::BaseIdType                               get_id() const;
				std::mt19937_64                                            &random_engine_ref() noexcept;
				KShared::Functional::KRandom::RandomEngineGenerator::Seed   random_seed() const noexcept;
				void                                                        pass_time();

				World(const WorldPreset &preset);

				bool remove(Organisms::Entities::EntityId id);
				bool add(Organisms::Entities::Entity &&entity);
				bool update(Organisms::Entities::EntityId id, const KShared::Math::Vec::Vec2 &new_position);

				bool exists_entity(Karkinolution::Organisms::Entities::EntityId id) const;

				Organisms::Entities::Entity                      &at_entity(Organisms::Entities::EntityId id);
				const Karkinolution::Organisms::Entities::Entity &at_entity(Organisms::Entities::EntityId id) const;

				Organisms::Nature::NatureEntity       &at_nature(Organisms::Nature::NatureId id);
				const Organisms::Nature::NatureEntity &at_nature(Organisms::Nature::NatureId id) const;

				Karkinolution::Organisms::Entities::Creature::Creature &
				at_creature(Karkinolution::Organisms::Entities::EntityId id);
				const Karkinolution::Organisms::Entities::Creature::Creature &
				at_creature(Karkinolution::Organisms::Entities::EntityId id) const;

				void push_death_event(Organisms::Entities::EntityId creature_id);
				void push_attack_event(Organisms::Entities::EntityId attacker_id,
									   Organisms::Entities::EntityId attacked_id,
									   float                         effective_damage);

				std::optional<Events::Entry> pop_event() {
					return events_queue_.pop_front();
				}
		};

	} // namespace World
} // namespace Karkinolution
