#pragma once

#include "karkinolution/organism/entities/creature/actions/presets.hpp"
#include "karkinolution/organism/foods/foods.hpp"
#include "karkinolution/terrain/soil/soil.hpp"
#include "shared/math/stats/compile_values.hpp"

#include <karkinolution/organism/entities/creature/brain/intents.hpp>
#include <karkinolution/organism/entities/creature/brain/perception/perception.hpp>
#include <karkinolution/organism/entities/creature/creature.hpp>
#include <karkinolution/organism/entities/creature/ontology.hpp>
#include <karkinolution/organism/values.hpp>
#include <karkinolution/organism/world_interface.hpp>
#include <random>
#include <variant>

namespace Karkinolution::Organisms::Entities::Creature::Brain::Instincts {
	namespace BrainFeelingsCalculator {
		NormalizedValue<float> pregnancy_risK(const Creature &creature);
		NormalizedValue<float> fear(const Creature &creature);
	} // namespace BrainFeelingsCalculator

	namespace ScorerIntents {
		float score_find_food(const Creature &creature);
		float score_nothing(const Creature &creature);
		float score_current_intent(const Creature &creature);
	} // namespace ScorerIntents

	struct ScoredIntent {
			Intents::Types type;
			float          score;
	};

	namespace Instincts {
		Intents::Types take(const Creature &creature);
	} // namespace Instincts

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

	namespace PlannerFindFood {
		inline constexpr KShared::Math::Geometry::Radius FIND_FOOD_RADIUS{5};
		inline constexpr double                          MIN_DISTANCE_TO_EAT = 0.5;
		inline constexpr double MIN_SQUARED_DISTANCE_TO_EAT = MIN_DISTANCE_TO_EAT * MIN_DISTANCE_TO_EAT;

		struct Goal {
				Vec2                                                               position;
				FoodHint                                                           hint;
				std::variant<EntityId, Karkinolution::Organisms::Nature::NatureId> id;

				// hint == GRASS -> id = SoilPiecId
				// hint == RAW_MEAT -> id = Id
		};

		std::optional<Goal>
		choose_goal(const Creature                                                                    &creature,
					const Karkinolution::Organisms::Entities::Creature::Brain::Perception::Perception &perception);
		FindFoodPresets
		plan(const Creature                                                                    &creature,
			 const Karkinolution::Organisms::Entities::Creature::Brain::Perception::Perception &perception);
	} // namespace PlannerFindFood

	namespace PlannerNothing {
		NothingPresets
		plan(std::mt19937_64                                                                   &engine,
			 const Creature                                                                    &creature,
			 const Karkinolution::Organisms::Entities::Creature::Brain::Perception::Perception &perception);
	} // namespace PlannerNothing

	namespace PlannerAttack {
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
					  choose_target(std::mt19937_64                                                                   &engine,
									const Creature                                                                    &creature,
									const Karkinolution::Organisms::Entities::Creature::Brain::Perception::Perception &perception);
		AttackPresets plan(const Creature &creature, Karkinolution::Organisms::WorldInterface &world);
	} // namespace PlannerAttack

	namespace Planner {
		AllIntentPresets
		resolve_intent(std::mt19937_64                                                                   &engine,
					   const Creature                                                                    &creature,
					   Karkinolution::Organisms::WorldInterface                                          &world,
					   const Karkinolution::Organisms::Entities::Creature::Brain::Perception::Perception &perception);
		std::optional<Actions::AllPresets>
		plan(std::mt19937_64                                                                   &engine,
			 const Creature                                                                    &creature,
			 Karkinolution::Organisms::WorldInterface                                          &world,
			 const Karkinolution::Organisms::Entities::Creature::Brain::Perception::Perception &perception);
	} // namespace Planner
} // namespace Karkinolution::Organisms::Entities::Creature::Brain::Instincts
