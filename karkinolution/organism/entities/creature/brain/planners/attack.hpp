#pragma once

#include "karkinolution/organism/entities/creature/brain/planners/presets.hpp"
#include "shared/math/geometry/models.hpp"

#include <karkinolution/organism/entities/creature/brain/perception/perception.hpp>
#include <karkinolution/organism/entities/creature/creature.hpp>
#include <karkinolution/organism/entities/identity.hpp>
#include <optional>
#include <random>

namespace Karkinolution::Organisms::Entities::Creature::Brain::Planners::Attack {
	inline constexpr KShared::Math::Geometry::Radius ATTACK_SEARCH_RADIUS{1.5};
	inline constexpr double                          MAX_DISTANCE_TO_ATTACK    = 0.7;
	inline constexpr double                          APPROACH_DISTANCE         = 0.5;
	inline constexpr double                          TERRITORIAL_ATTACK_CHANCE = 1.0 / 4.0;
	inline constexpr float                           LIFE_SCORE_WEIGHT         = 1.0f / 3.0f;
	inline constexpr float                           ENERGY_SCORE_WEIGHT       = 1.0f / 3.0f;
	inline constexpr float                           SIZE_SCORE_WEIGHT         = 1.0f / 3.0f;
	inline constexpr double                          MIN_ATTRIBUTE_SCORE_TOTAL = 0.0;
	inline constexpr double                          NEUTRAL_ATTRIBUTE_SCORE   = 0.5;

	std::optional<EntityId>
	choose_target(std::mt19937_64 &engine, const Creature &creature, const Perception::Perception &perception);
	AttackPresets plan(const Creature &creature, const Perception::Perception &perception);
} // namespace Karkinolution::Organisms::Entities::Creature::Brain::Planners::Attack
