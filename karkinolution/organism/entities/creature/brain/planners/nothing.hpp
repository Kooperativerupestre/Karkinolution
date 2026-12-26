#pragma once

#include "karkinolution/organism/entities/creature/brain/planners/presets.hpp"

#include <karkinolution/organism/entities/creature/brain/perception/perception.hpp>
#include <karkinolution/organism/entities/creature/creature.hpp>
#include <random>

namespace Karkinolution::Organisms::Entities::Creature::Brain::Planners::Nothing {
	NothingPresets plan(std::mt19937_64 &engine, const Creature &creature, const Perception::Perception &perception);
} // namespace Karkinolution::Organisms::Entities::Creature::Brain::Planners::Nothing
