#pragma once

#include "karkinolution/organism/entities/creature/actions/presets.hpp"
#include "karkinolution/organism/entities/creature/brain/planners/presets.hpp"

#include <karkinolution/organism/entities/creature/brain/perception/perception.hpp>
#include <karkinolution/organism/entities/creature/creature.hpp>
#include <optional>
#include <random>

namespace Karkinolution::Organisms::Entities::Creature::Brain::Planners {
	AllIntentPresets
	resolve_intent(std::mt19937_64 &engine, const Creature &creature, const Perception::Perception &perception);
	std::optional<Actions::AllPresets>
	plan(std::mt19937_64 &engine, const Creature &creature, const Perception::Perception &perception);
} // namespace Karkinolution::Organisms::Entities::Creature::Brain::Planners
