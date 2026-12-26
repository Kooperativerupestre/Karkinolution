#pragma once

#include "karkinolution/organism/entities/creature/brain/planners/presets.hpp"
#include "karkinolution/organism/foods/foods.hpp"
#include "karkinolution/organism/nature/natures.hpp"
#include "shared/math/geometry/models.hpp"
#include "shared/math/physic/vec/model.hpp"

#include <karkinolution/organism/entities/creature/brain/perception/perception.hpp>
#include <karkinolution/organism/entities/creature/creature.hpp>
#include <karkinolution/organism/entities/identity.hpp>
#include <optional>
#include <variant>

namespace Karkinolution::Organisms::Entities::Creature::Brain::Planners::FindFood {
	inline constexpr KShared::Math::Geometry::Radius FIND_FOOD_RADIUS{5};
	inline constexpr double                          MIN_DISTANCE_TO_EAT = 0.5;
	inline constexpr double MIN_SQUARED_DISTANCE_TO_EAT                  = MIN_DISTANCE_TO_EAT * MIN_DISTANCE_TO_EAT;

	struct Goal {
			Vec2                                                               position;
			FoodHint                                                           hint;
			std::variant<EntityId, Karkinolution::Organisms::Nature::NatureId> id;

			// hint == GRASS -> id = SoilPieceId
			// hint == RAW_MEAT -> id = EntityId
	};

	std::optional<Goal> choose_goal(const Creature &creature, const Perception::Perception &perception);
	FindFoodPresets     plan(const Creature &creature, const Perception::Perception &perception);
} // namespace Karkinolution::Organisms::Entities::Creature::Brain::Planners::FindFood
