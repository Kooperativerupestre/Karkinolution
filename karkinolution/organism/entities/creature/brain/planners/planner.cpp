#include "karkinolution/organism/entities/creature/brain/planners/planner.hpp"

#include "karkinolution/organism/entities/creature/brain/brain.hpp"
#include "karkinolution/organism/entities/creature/brain/planners/attack.hpp"
#include "karkinolution/organism/entities/creature/brain/planners/find_food.hpp"
#include "karkinolution/organism/entities/creature/brain/planners/nothing.hpp"

#include <karkinolution/organism/entities/creature/brain/intents.hpp>
#include <utility>
#include <variant>

namespace Karkinolution::Organisms::Entities::Creature::Brain::Planners {
	AllIntentPresets
	resolve_intent(std::mt19937_64 &engine, const Creature &creature, const Perception::Perception &perception) {
		if (creature.brain.intent.type == Intents::Types::NOTHING) {
			return Nothing::plan(engine, creature, perception);
		} else if (creature.brain.intent.type == Intents::Types::FIND_FOOD) {
			return FindFood::plan(creature, perception);
		} else if (creature.brain.intent.type == Intents::Types::ATTACK) {
			return Attack::plan(creature, perception);
		}

		std::unreachable();
	}

	std::optional<Actions::AllPresets>
	plan(std::mt19937_64 &engine, const Creature &creature, const Perception::Perception &perception) {
		const auto output = resolve_intent(engine, creature, perception);

		if (std::holds_alternative<FindFoodPresets>(output)) {
			const auto &preset = std::get<FindFoodPresets>(output);

			if (std::holds_alternative<Actions::EatPreset>(preset.value)) {
				return std::get<Actions::EatPreset>(preset.value);
			} else if (std::holds_alternative<Actions::MovePreset>(preset.value)) {
				return std::get<Actions::MovePreset>(preset.value);
			} else if (std::holds_alternative<std::monostate>(preset.value)) {
				return std::nullopt;
			}
			std::unreachable();
		} else if (std::holds_alternative<NothingPresets>(output)) {
			const auto &preset = std::get<NothingPresets>(output);

			if (std::holds_alternative<Actions::MovePreset>(preset.value)) {
				return std::get<Actions::MovePreset>(preset.value);
			} else if (std::holds_alternative<std::monostate>(preset.value)) {
				return std::nullopt;
			}
			std::unreachable();
		} else if (std::holds_alternative<AttackPresets>(output)) {
			const auto &preset = std::get<AttackPresets>(output);
			if (std::holds_alternative<Actions::MovePreset>(preset.value)) {
				return std::get<Actions::MovePreset>(preset.value);
			} else if (std::holds_alternative<Actions::AttackPreset>(preset.value)) {
				return std::get<Actions::AttackPreset>(preset.value);
			} else if (std::holds_alternative<std::monostate>(preset.value)) {
				return std::nullopt;
			}
		}
		std::unreachable();
	}
} // namespace Karkinolution::Organisms::Entities::Creature::Brain::Planners
