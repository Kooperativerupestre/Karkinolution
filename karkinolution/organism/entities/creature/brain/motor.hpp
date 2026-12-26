#pragma once
#include "karkinolution/organism/entities/creature/brain/intents.hpp"

#include <karkinolution/organism/entities/creature/brain/brain.hpp>
#include <karkinolution/organism/entities/creature/brain/perception/perception.hpp>
#include <karkinolution/organism/world_interface.hpp>

namespace Karkinolution::Organisms::Entities::Creature::Brain::Motor {
	// idempotent, returns if switched
	bool switch_intent(Brain &brain, const Intents::Extras::Generic &extra);
	void run(Creature                                                                          &creature,
			 const Karkinolution::Organisms::Entities::Creature::Brain::Perception::Perception &perception,
			 std::mt19937_64                                                                   &engine);
} // namespace Karkinolution::Organisms::Entities::Creature::Brain::Motor