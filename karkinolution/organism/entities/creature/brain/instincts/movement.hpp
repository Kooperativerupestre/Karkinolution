#pragma once

#include <karkinolution/organism/entities/creature/brain/perception/perception.hpp>
#include <karkinolution/organism/entities/creature/creature.hpp>
#include <shared/math/physic/vec/model.hpp>

namespace Karkinolution::Organisms::Entities::Creature::Brain::Instincts {
	namespace Movement {

		inline constexpr double STEP_X = 0.5; // Meters, following Karkinolution's unit of measurement
		inline constexpr double STEP_Y = 0.5; // Meters, following Karkinolution's unit of measurement

		Vec2
		get_best_next_move_to_reach(const Creature &creature, Vec2 target, const Perception::Perception &perception);
	} // namespace Movement
} // namespace Karkinolution::Organisms::Entities::Creature::Brain::Instincts