#pragma once

#include "karkinolution/organism/entities/creature/creature.hpp"
#include "karkinolution/organism/entities/entities.hpp"
#include "karkinolution/organism/entities/identity.hpp"
#include "karkinolution/terrain/natures_map.hpp"
#include "karkinolution/world/events/event.hpp"
#include "karkinolution/world/events/queue.hpp"
#include "shared/math/physic/vec/model.hpp"
#include "shared/math/units.hpp"

#include <karkinolution/terrain/entity_map.hpp>
#include <karkinolution/terrain/natures_map.hpp>
#include <karkinolution/terrain/terrain.hpp>
#include <karkinolution/world/id.hpp>
#include <karkinolution/world/preset.hpp>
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
				KShared::Functional::KRandom::RandomEngineGenerator random_engine;

				Karkinolution::Terrain::EntityMap                    entity_map;
				Karkinolution::Organisms::Entities::EntitiesRegistry entities_registry;
				Karkinolution::Terrain::NaturesMap                   natures;
				Karkinolution::Terrain::Territory                    territory;
				int                                                  time = 0;
				Events::EventsQueue                                  events_queue;
				// Identity stays globally generated so equal simulation seeds still produce distinct worlds.
				WorldId id;

				Events::DeathEvent::Death make_death_event(Organisms::Entities::EntityId id) const {
					return {id, time};
				}

			public:

				const Karkinolution::Terrain::EntityMap &see_entity_map() const {
					return entity_map;
				}

				const Karkinolution::Organisms::Entities::EntitiesRegistry &see_entities_registry() const {
					return entities_registry;
				}

				const Karkinolution::Terrain::NaturesMap &see_natures() const {
					return natures;
				}

				const Karkinolution::Terrain::Territory &see_territory() const {
					return territory;
				}

				Karkinolution::Terrain::Territory &see_territory() {
					return territory;
				}

				KShared::Core::Id::BaseIdType get_id() const {
					return id;
				}

				std::mt19937_64 &random_engine_ref() noexcept {
					return random_engine.engine();
				}

				KShared::Functional::KRandom::RandomEngineGenerator::Seed random_seed() const noexcept {
					return random_engine.seed();
				}

				void pass_time() {
					++time;
				}

				World(const WorldPreset &preset);

				bool remove(Karkinolution::Organisms::Entities::EntityId id);
				bool add(Karkinolution::Organisms::Entities::Entity &&entity);
				bool update(Karkinolution::Organisms::Entities::EntityId id,
							const KShared::Math::Vec::Vec2              &new_position);

				bool exists_entity(Karkinolution::Organisms::Entities::EntityId id) const {
					return entities_registry.exists(id) && entity_map.has_entity(id);
				}

				Karkinolution::Organisms::Entities::Entity &at_entity(Karkinolution::Organisms::Entities::EntityId id) {
					return entities_registry.at(id);
				}

				const Karkinolution::Organisms::Entities::Entity &
				at_entity(Karkinolution::Organisms::Entities::EntityId id) const {
					return entities_registry.at(id);
				}

				Karkinolution::Organisms::Entities::Creature::Creature &
				at_creature(Karkinolution::Organisms::Entities::EntityId id) {
					return entities_registry.at_creature(id);
				}

				const Karkinolution::Organisms::Entities::Creature::Creature &
				at_creature(Karkinolution::Organisms::Entities::EntityId id) const {
					return entities_registry.at_creature(id);
				}

				void push_death_event(Organisms::Entities::EntityId creature_id) {
					events_queue.push_back(make_death_event(creature_id));
				}
		};

	} // namespace World
} // namespace Karkinolution
