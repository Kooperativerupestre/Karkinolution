#pragma once

#include "karkinolution/organism/entities/entities.hpp"
#include "karkinolution/organism/entities/identity.hpp"
#include "karkinolution/organism/nature/identity.hpp"
#include "karkinolution/organism/nature/natures.hpp"
#include "karkinolution/terrain/soil/soil.hpp"
#include "shared/math/geometry/models.hpp"
#include "shared/math/physic/vec/model.hpp"
#include "shared/math/units.hpp"

#include <optional>
#include <random>
#include <vector>

namespace Karkinolution::World {
	class World;
} // namespace Karkinolution::World

namespace Karkinolution {
	namespace Organisms {
		// NO motor function, or anything inside the organisms folder that interacts with the world, should touch
		// the world directly. This class is the interface built on top of the world and must be used instead.
		// Any failure in an operation performed by the world—such as a remove or add that fails—MUST
		// throw explicitly.
		class WorldInterface {
			private:

				World::World &world;

			public:

				explicit WorldInterface(World::World &world);

				// Removes the creature upon death; throws if it cannot be removed. Logs the death in the world events.
				// TODO: Add more detailed causes of death (or at least consider this idea)
				void on_creature_death(Entities::EntityId id);

				// attacker_id and attacked_id must identify creatures; effective_damage is the target's actual life
				// loss. The interface supplies the current world tick when it adds the event.
				void on_creature_attack(Entities::EntityId attacker_id,
										Entities::EntityId attacked_id,
										float              effective_damage);

				// Removes the corpse when it expires/is ready to disappear; throws if it cannot be removed.
				// TODO: Add a specific event for corpse expiration
				void on_corpse_expiration(Entities::EntityId id);

				// Removes the embryo upon death; throws if it cannot be removed.
				// TODO: Add a specific event or expand the current Death event to accommodate embryo deaths
				void on_embryo_death(Entities::EntityId id);

				const KShared::Math::Units::Size &territory_size() const;

				Entities::Entity       &at_entity(Entities::EntityId id);
				const Entities::Entity &at_entity(Entities::EntityId id) const;
				bool                    exists_entity(Entities::EntityId id) const;

				const Terrain::Soil::SoilPiece &at_soil(Terrain::Soil::SoilPieceId id) const;
				const Nature::NatureEntity     &at_nature(Nature::NatureId id) const;
				Nature::NatureEntity           &at_nature(Nature::NatureId id);

				bool can_contain(const KShared::Math::Units::Size &size,
								 const KShared::Math::Vec::Vec2   &position) const;

				std::optional<Entities::EntityId>
				if_find_one_entity_stop(const KShared::Math::Units::Size &size,
										const KShared::Math::Vec::Vec2   &position) const;

				std::optional<Entities::EntityId> if_find_one_entity_stop(const KShared::Math::Units::Size &size,
																		  const KShared::Math::Vec::Vec2   &position,
																		  Entities::EntityId exclude_this_id) const;

				std::optional<Entities::EntityId>
				if_find_one_entity_stop(const KShared::Math::Units::Size      &size,
										const KShared::Math::Vec::Vec2        &position,
										const std::vector<Entities::EntityId> &exclude_these_ids) const;


				std::vector<Entities::EntityId> find_entities(const KShared::Math::Units::Size &size,
															  const KShared::Math::Vec::Vec2   &position) const;

				std::vector<Terrain::Soil::SoilPieceId> find_soils(const KShared::Math::Geometry::Radius &radius,
																   const KShared::Math::Vec::Vec2 &position) const;

				std::vector<Nature::NatureId> find_natures(const KShared::Math::Geometry::Radius &radius,
														   const KShared::Math::Vec::Vec2        &position) const;

				std::vector<Nature::NatureId> find_natures(const KShared::Math::Units::Size &size,
														   const KShared::Math::Vec::Vec2   &position) const;

				// Attempts to move the entity. Only works with Creature. Throws if the move fails in World.
				void move(Entities::EntityId id, const KShared::Math::Vec::Vec2 &new_position);

				std::mt19937_64 &random_engine_ref();
		};
	} // namespace Organisms
} // namespace Karkinolution
