#pragma once

#include "karkinolution/organism/entities/creature/actions/presets.hpp"

#include <variant>

namespace Karkinolution::Organisms::Entities::Creature::Brain::Planners {
	struct FindFoodPresets {
			std::variant<Actions::MovePreset, Actions::EatPreset, std::monostate> value;

			FindFoodPresets(std::variant<Actions::MovePreset, Actions::EatPreset, std::monostate> value)
				: value(value) {}
	};

	struct NothingPresets {
			std::variant<Actions::MovePreset, std::monostate> value;

			NothingPresets(std::variant<Actions::MovePreset, std::monostate> value)
				: value(value) {}
	};

	struct AttackPresets {
			std::variant<Actions::MovePreset, Actions::AttackPreset, std::monostate> value;

			AttackPresets(std::variant<Actions::MovePreset, Actions::AttackPreset, std::monostate> value)
				: value(value) {}
	};

	using AllIntentPresets = std::variant<FindFoodPresets, NothingPresets, AttackPresets>;
} // namespace Karkinolution::Organisms::Entities::Creature::Brain::Planners
