#include "shared/math/physic/vec/model.hpp"

#include <algorithm>
#include <karkinolution/organism/entities/creature/brain/instincts/movement.hpp>

namespace Karkinolution::Organisms::Entities::Creature::Brain::Instincts {

	Vec2 Movement::get_best_next_move_to_reach(const Creature               &creature,
											   Vec2                          target,
											   const Perception::Perception &perception) {


		const auto own_position = creature.position;


		const auto distance = own_position.distance_to(target);

		if (distance <= std::min(STEP_X, STEP_Y)) {
			return target;
		}

		const auto x_piece = STEP_X / distance;
		const auto y_piece = STEP_Y / distance;


		return Vec2{own_position.x + (target.x - own_position.x) * x_piece,
					own_position.y + (target.y - own_position.y) * y_piece};
	}
} // namespace Karkinolution::Organisms::Entities::Creature::Brain::Instincts
