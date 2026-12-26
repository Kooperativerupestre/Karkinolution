#include "karkinolution/organism/entities/creature/brain/planners/find_food.hpp"

#include "karkinolution/organism/entities/creature/actions/presets.hpp"
#include "karkinolution/organism/entities/creature/brain/instincts/metabolism.hpp"
#include "shared/math/stats/compile_values.hpp"

#include <karkinolution/organism/entities/creature/brain/instincts/movement.hpp>
#include <karkinolution/organism/entities/creature/brain/perception/perception.hpp>
#include <karkinolution/organism/entities/creature/creature.hpp>
#include <optional>
#include <variant>

namespace Karkinolution::Organisms::Entities::Creature::Brain::Planners::FindFood {
	std::optional<Goal> choose_goal(const Creature &creature, const Perception::Perception &perception) {
		const auto output = Perception::PerceptionAnalyzer::reduce(perception, FIND_FOOD_RADIUS);

		std::optional<Instincts::FoodCandidate>                                           food_canditate = std::nullopt;
		NormalizedValue<float>                                                            best_score{0.0};
		std::optional<std::variant<EntityId, Karkinolution::Organisms::Nature::NatureId>> id = std::nullopt;

		for (const auto &_entity : output.resolved_entities()) {
			const auto &entity = _entity.get();
			if (std::holds_alternative<Perception::PerceivedCorpse>(entity)) {
				const auto              &corpse      = std::get<Perception::PerceivedCorpse>(entity);
				Instincts::FoodCandidate current_f_c = Instincts::Metabolism::make_corpse_canditate(corpse);

				const auto current_score = Instincts::Metabolism::preference(current_f_c, creature, perception);

				if (!food_canditate || best_score < current_score) {
					food_canditate = current_f_c;
					best_score     = current_score;
					id             = corpse.id;
				}
			}
		}

		for (const auto &_nature : output.resolve_natures()) {
			const auto &nature = _nature.get();
			if (std::holds_alternative<Perception::PerceivedGrass>(nature)) {
				const auto              &grass       = std::get<Perception::PerceivedGrass>(nature);
				Instincts::FoodCandidate current_f_c = Instincts::Metabolism::make_grass_candidate(grass);

				const auto current_score = Instincts::Metabolism::preference(current_f_c, creature, perception);

				if (!food_canditate || best_score < current_score) {
					food_canditate = current_f_c;
					best_score     = current_score;
					id             = grass.id;
				}
			}
		}

		if (!food_canditate) {
			return std::nullopt;
		}

		if (!id.has_value()) {
			return std::nullopt;
		}

		return Goal{.position = food_canditate->position, .hint = food_canditate->hint, .id = id.value()};
	}

	FindFoodPresets plan(const Creature &creature, const Perception::Perception &perception) {
		const auto goal_ = choose_goal(creature, perception);

		if (!goal_.has_value()) {
			return FindFoodPresets{std::monostate()};
		}
		const auto &goal = goal_.value();

		if (goal.position.distance_squared_to(creature.position) > MIN_SQUARED_DISTANCE_TO_EAT) {
			return FindFoodPresets{Actions::MovePreset{
				.new_coord = Instincts::Movement::get_best_next_move_to_reach(creature, goal.position, perception)}};
		}
		return FindFoodPresets{Actions::EatPreset{.hint = goal.hint, .id = goal.id}};
	}
} // namespace Karkinolution::Organisms::Entities::Creature::Brain::Planners::FindFood
