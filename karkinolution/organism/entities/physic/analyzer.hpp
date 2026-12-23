#pragma once
#include "karkinolution/organism/entities/entities.hpp"
#include "karkinolution/organism/entities/identity.hpp"
#include "karkinolution/terrain/entity_map.hpp"
#include "karkinolution/terrain/terrain.hpp"
#include "shared/math/physic/vec/model.hpp"

#include <karkinolution/organism/world_interface.hpp>
#include <optional>

namespace Karkinolution {
	namespace Organisms {
		namespace Entities {
			namespace Physics {
				class Analyzer {
					private:

						const WorldInterface &world;

					public:

						Analyzer(const WorldInterface &world)
							: world(world) {}


						enum class CanBeOutput : uint8_t {
							OVERLAP     = 1,
							OUTSIDE_MAP = 2,
							OK          = 3
						};

						CanBeOutput
						can_be(const Vec2 &position, const Size &size, std::optional<EntityId> exclude_id) const;
						CanBeOutput can_be(const Entity &entity) const;
				}; // namespace Analyzer
			} // namespace Physics
		} // namespace Entities
	} // namespace Organisms
} // namespace Karkinolution