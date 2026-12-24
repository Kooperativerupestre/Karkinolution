#include "karkinolution/world/world.hpp"

#include "karkinolution/organism/entities/entities.hpp"
#include "karkinolution/organism/entities/identity.hpp"
#include "karkinolution/organism/nature/identity.hpp"
#include "karkinolution/organism/nature/natures.hpp"
#include "karkinolution/terrain/terrain.hpp"
#include "karkinolution/world/nature_generator.hpp"

#include <functional>
#include <iostream>
#include <karkinolution/terrain/terrain_gen.hpp>
#include <utility>
using namespace Karkinolution::World;

namespace Karkinolution::World {
	Events::DeathEvent::Death World::make_death_event(Organisms::Entities::EntityId id) const {
		return {id, time_};
	}

	const Karkinolution::Terrain::EntityMap &World::entity_map() const {
		return entity_map_;
	}

	const Karkinolution::Organisms::Entities::EntitiesRegistry &World::entities_registry() const {
		return entities_registry_;
	}

	const Karkinolution::Terrain::NaturesMap &World::natures() const {
		return natures_;
	}

	const Karkinolution::Terrain::Territory &World::territory() const {
		return territory_;
	}

	Karkinolution::Terrain::Territory &World::territory() {
		return territory_;
	}

	KShared::Core::Id::BaseIdType World::get_id() const {
		return id_;
	}

	std::mt19937_64 &World::random_engine_ref() noexcept {
		return random_engine_.engine();
	}

	KShared::Functional::KRandom::RandomEngineGenerator::Seed World::random_seed() const noexcept {
		return random_engine_.seed();
	}

	void World::pass_time() {
		++time_;
	}

	bool World::remove(Karkinolution::Organisms::Entities::EntityId id) {
		if (!exists_entity(id)) {
			return false;
		}
		entities_registry_.remove(id);
		entity_map_.remove(id);
		return true;
	}

	bool World::add(Organisms::Entities::Entity &&entity) {
		const auto id                  = Organisms::Entities::EntityGetters::get_id(entity);
		const auto was_inserted_on_map = entity_map_.add(id,
														 Organisms::Entities::EntityGetters::get_position(entity),
														 Organisms::Entities::EntityGetters::get_size(entity),
														 territory_);


		if (!was_inserted_on_map) {
			return false;
		}
		const auto was_insrted_on_registry = entities_registry_.add(std::move(entity));

		if (!was_insrted_on_registry) {
			for (size_t i = 0; i < 5; i++) {
				if (!entity_map_.remove(id)) {
					continue;
				}
				return false;
			}
			std::cout << "Couldn't remove entity. Entity with id {} exists in map, but it doesn't "
						 "exist in registry\n";
			return false;
		}

		return true;
	}

	bool World::update(Karkinolution::Organisms::Entities::EntityId id, const KShared::Math::Vec::Vec2 &new_position) {
		if (!exists_entity(id)) {
			return false;
		}

		auto &entity   = entities_registry_.at(id);
		auto &position = Organisms::Entities::EntityGetters::get_position(entity);
		if (!entity_map_.update_coord(id,
									  Organisms::Entities::EntityGetters::get_size(entity),
									  position,
									  new_position,
									  territory_)) {
			return false;
		}
		position = new_position;
		return true;
	}

	bool World::exists_entity(Karkinolution::Organisms::Entities::EntityId id) const {
		return entities_registry_.exists(id) && entity_map_.has_entity(id);
	}

	Karkinolution::Organisms::Entities::Entity &World::at_entity(Karkinolution::Organisms::Entities::EntityId id) {
		return entities_registry_.at(id);
	}

	const Organisms::Entities::Entity &World::at_entity(Organisms::Entities::EntityId id) const {
		return entities_registry_.at(id);
	}

	Organisms::Entities::Creature::Creature &World::at_creature(Organisms::Entities::EntityId id) {
		return entities_registry_.at_creature(id);
	}

	const Organisms::Nature::NatureEntity &World::at_nature(Organisms::Nature::NatureId id) const {
		return natures_.registry().at(id);
	}

	Organisms::Nature::NatureEntity &World::at_nature(Organisms::Nature::NatureId id) {
		return natures_.registry().at(id);
	}

	const Karkinolution::Organisms::Entities::Creature::Creature &
	World::at_creature(Karkinolution::Organisms::Entities::EntityId id) const {
		return entities_registry_.at_creature(id);
	}

	void World::push_death_event(Organisms::Entities::EntityId creature_id) {
		events_queue_.push_back(make_death_event(creature_id));
		if (on_event_push_callback_) {
			std::invoke(on_event_push_callback_.value());
		}
	}

	void World::push_attack_event(Organisms::Entities::EntityId attacker_id,
								  Organisms::Entities::EntityId attacked_id,
								  float                         effective_damage) {
		events_queue_.push_back(Events::AttackEvent::Attack{attacker_id, attacked_id, effective_damage, time_});
		if (on_event_push_callback_) {
			std::invoke(on_event_push_callback_.value());
		}
	}

	World::World(const WorldPreset &preset)
		: random_engine_(preset.seed
							 ? std::optional<KShared::Functional::KRandom::RandomEngineGenerator::Seed>{static_cast<
								   KShared::Functional::KRandom::RandomEngineGenerator::Seed>(*preset.seed)}
							 : std::nullopt)
		, entity_map_(preset.size)
		, natures_(preset.size)
		, territory_(Terrain::TerrainFactory::gen_terrain(preset.size,
														  static_cast<int>(random_engine_.seed()),
														  Terrain::TerrainFactory::TerrainScale::NORMAL,
														  preset.epsilon,
														  0.55,
														  0.65,
														  random_engine_.engine()))
		, id_(KShared::Core::Id::gen_id()) {

		auto grasses = Organisms::Nature::NatureGenerator::make_grasses(territory_, random_engine_.engine());

		for (auto &grass : grasses) {
			const auto id = grass.build_id();
			natures_.add(id, std::move(grass));
		}
	}
} // namespace Karkinolution::World
