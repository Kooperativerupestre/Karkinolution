#include "karkinolution/organism/world_interface.hpp"

#include "karkinolution/organism/entities/identity.hpp"
#include "karkinolution/organism/nature/identity.hpp"
#include "karkinolution/organism/nature/natures.hpp"
#include "karkinolution/world/world.hpp"
#include "shared/core/error.hpp"

#include <format>
#include <optional>

namespace Karkinolution::Organisms {
	WorldInterface::WorldInterface(World::World &world)
		: world(world) {}

	void WorldInterface::on_creature_death(Entities::EntityId id) {
		if (id.type != Entities::EntityTypes::CREATURE) {
			throw KShared::Errors::InvariantError{
				std::format("World organism interface on_creature_death function called with id.type != creature")};
		}
		const auto has_removed = world.remove(id);

		if (!has_removed) {
			throw KShared::Errors::InvariantError{
				std::format("World organism interface on_creature_death function called, but "
							"entity with id {} could not be removed",
							id.value)};
		}
		world.push_death_event(id);
	}

	void WorldInterface::on_creature_attack(Entities::EntityId attacker_id,
											Entities::EntityId attacked_id,
											float              effective_damage) {
		if (attacker_id.type != Entities::EntityTypes::CREATURE
			|| attacked_id.type != Entities::EntityTypes::CREATURE) {
			throw KShared::Errors::InvariantError{"World organism interface on_creature_attack requires creature IDs"};
		}
		world.push_attack_event(attacker_id, attacked_id, effective_damage);
	}

	void WorldInterface::on_corpse_expiration(Entities::EntityId id) {
		if (id.type != Entities::EntityTypes::CORPSE) {
			throw KShared::Errors::InvariantError{
				std::format("World organism interface on_corpse_expiration function called with id.type != corpse")};
		}

		const auto removed = world.remove(id);

		if (!removed) {
			throw KShared::Errors::InvariantError{
				std::format("World organism interface on_corpse_expiration function called, but entity "
							"with id {} could not be removed",
							id.value)};
		}
	}

	void WorldInterface::on_embryo_death(Entities::EntityId id) {
		if (id.type != Entities::EntityTypes::EMBRYO) {
			throw KShared::Errors::InvariantError{
				std::format("World organism interface on_embryo_death function called with id.type != embryo")};
		}

		const auto removed = world.remove(id);

		if (!removed) {
			throw KShared::Errors::InvariantError{
				std::format("World organism interface on_embryo_death function called, but entity "
							"with id {} could not be removed",
							id.value)};
		}
	}

	const KShared::Math::Units::Size &WorldInterface::territory_size() const {
		return world.territory().size();
	}

	Entities::Entity &WorldInterface::at_entity(Entities::EntityId id) {
		return world.at_entity(id);
	}

	const Entities::Entity &WorldInterface::at_entity(Entities::EntityId id) const {
		return world.entities_registry().at(id);
	}

	bool WorldInterface::exists_entity(Entities::EntityId id) const {
		return world.entities_registry().exists(id);
	}

	const Terrain::Soil::SoilPiece &WorldInterface::at_soil(Terrain::Soil::SoilPieceId id) const {
		return world.territory().registry().at(id);
	}

	const Nature::NatureEntity &WorldInterface::at_nature(Nature::NatureId id) const {
		return world.natures().registry().at(id);
	}

	Nature::NatureEntity &WorldInterface::at_nature(Nature::NatureId id) {
		return world.at_nature(id);
	}

	bool WorldInterface::can_contain(const KShared::Math::Units::Size &size,
									 const KShared::Math::Vec::Vec2   &position) const {
		return world.entity_map().can_contain(size, position);
	}

	std::optional<Entities::EntityId>
	WorldInterface::if_find_one_entity_stop(const KShared::Math::Units::Size &size,
											const KShared::Math::Vec::Vec2   &position) const {
		return world.entity_map().if_find_one_stop(size, position);
	}

	std::optional<Entities::EntityId>
	WorldInterface::if_find_one_entity_stop(const KShared::Math::Units::Size &size,
											const KShared::Math::Vec::Vec2   &position,
											Entities::EntityId                exclude_this_id) const {
		return world.entity_map().if_find_one_stop(size, position, exclude_this_id);
	}

	std::optional<Entities::EntityId>
	WorldInterface::if_find_one_entity_stop(const KShared::Math::Units::Size      &size,
											const KShared::Math::Vec::Vec2        &position,
											const std::vector<Entities::EntityId> &exclude_these_ids) const {
		return world.entity_map().if_find_one_stop(size, position, exclude_these_ids);
	}

	std::vector<Entities::EntityId> WorldInterface::find_entities(const KShared::Math::Units::Size &size,
																  const KShared::Math::Vec::Vec2   &position) const {
		return world.entity_map().find(size, position);
	}

	std::vector<Terrain::Soil::SoilPieceId> WorldInterface::find_soils(const KShared::Math::Geometry::Radius &radius,
																	   const KShared::Math::Vec::Vec2 &position) const {
		return world.territory().find(radius, position);
	}

	std::vector<Nature::NatureId> WorldInterface::find_natures(const KShared::Math::Geometry::Radius &radius,
															   const KShared::Math::Vec::Vec2        &position) const {
		return world.natures().find(radius, position);
	}

	std::vector<Nature::NatureId> WorldInterface::find_natures(const KShared::Math::Units::Size &size,
															   const KShared::Math::Vec::Vec2   &position) const {
		return world.natures().find(size, position);
	}

	void WorldInterface::move(Entities::EntityId id, const KShared::Math::Vec::Vec2 &new_position) {
		if (id.type != Entities::EntityTypes::CREATURE) {
			throw KShared::Errors::InvariantError{
				std::format("World organism interface move called with id.type != Creature")};
		}
		const auto has_moved = world.update(id, new_position);

		if (!has_moved) {
			throw KShared::Errors::InvariantError{
				std::format("World organism interface move function called, but entity with id {} could not be moved",
							id.value)};
		}
	}

	std::mt19937_64 &WorldInterface::random_engine_ref() {
		return world.random_engine_ref();
	}
} // namespace Karkinolution::Organisms
