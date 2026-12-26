#include "karkinolution/organism/entities/creature/brain/planners/attack.hpp"

#include "karkinolution/organism/entities/creature/actions/presets.hpp"
#include "karkinolution/organism/entities/creature/brain/brain.hpp"
#include "karkinolution/organism/entities/creature/brain/instincts/instincts.hpp"

#include <functional>
#include <karkinolution/organism/entities/creature/brain/intents.hpp>
#include <karkinolution/organism/entities/creature/ontology.hpp>
#include <limits>
#include <shared/functional/k_random.hpp>
#include <variant>
#include <vector>

namespace Karkinolution::Organisms::Entities::Creature::Brain::Planners::Attack {
	std::optional<EntityId>
	choose_target(std::mt19937_64 &engine, const Creature &creature, const Perception::Perception &perception) {
		using namespace Karkinolution::Organisms::Entities::Creature::Brain::Perception;

		std::vector<std::reference_wrapper<const PerceivedCreature>> candidates;
		for (const auto &entry : perception.entities()) {
			const auto &entity = entry.second;
			if (!std::holds_alternative<PerceivedCreature>(entity)) {
				continue;
			}
			const auto &target   = std::get<PerceivedCreature>(entity);
			const auto  distance = creature.position.distance_to(target.position);
			if (target.id != creature.build_id() && distance <= ATTACK_SEARCH_RADIUS.value) {
				candidates.emplace_back(target);
			}
		}

		if (candidates.empty()) {
			return std::nullopt;
		}

		const auto temperament = creature.genome.core_genome.temperament;

		if (temperament == Temperament::TERRITORIAL) {
			const auto &target          = KShared::Functional::KRandom::choice(engine, candidates).get();
			const auto  attack_decision = KShared::Functional::KRandom::choice_bool(engine, TERRITORIAL_ATTACK_CHANCE);
			if (attack_decision) {
				return target.id;
			}
			return std::nullopt;
		}

		if (temperament != Temperament::AGGRESSIVE) {
			return std::nullopt;
		}

		const PerceivedCreature* nearest_target           = nullptr;
		double                   nearest_distance_squared = std::numeric_limits<double>::max();
		for (const auto &candidate_ref : candidates) {
			const auto &candidate = candidate_ref.get();
			if (candidate.specie == creature.genome.core_genome.specie) {
				continue;
			}
			const auto distance_squared = creature.position.distance_squared_to(candidate.position);
			if (distance_squared < nearest_distance_squared) {
				nearest_distance_squared = distance_squared;
				nearest_target           = &candidate;
			}
		}

		if (nearest_target == nullptr) {
			return std::nullopt;
		}

		const auto own_life      = creature.body.vital.life.ratio().value();
		const auto target_life   = nearest_target->life.ratio().value();
		const auto own_energy    = creature.body.metabolism.energy.ratio().value();
		const auto target_energy = nearest_target->energy.ratio().value();
		const auto own_area      = creature.body.morphology.area().value;
		const auto target_area   = nearest_target->size.area().value;

		const auto relative_advantage = [](double own, double target) {
			const auto total = own + target;
			return total > MIN_ATTRIBUTE_SCORE_TOTAL ? own / total : NEUTRAL_ATTRIBUTE_SCORE;
		};
		const auto attack_score = static_cast<float>(relative_advantage(own_life, target_life)) * LIFE_SCORE_WEIGHT
			+ static_cast<float>(relative_advantage(own_energy, target_energy)) * ENERGY_SCORE_WEIGHT
			+ static_cast<float>(relative_advantage(own_area, target_area)) * SIZE_SCORE_WEIGHT;

		const auto current_intent_score = Instincts::ScorerIntents::score_current_intent(creature);
		if (attack_score > current_intent_score) {
			return nearest_target->id;
		}
		return std::nullopt;
	}

	AttackPresets plan(const Creature &creature, const Perception::Perception &perception) {
		const auto target_id = std::get<Intents::Extras::Attack>(creature.brain.extra).target_creature_id;
		if (!perception.exists(target_id)) {
			return AttackPresets{std::monostate{}};
		}
		const auto &target = std::get<Perception::PerceivedCreature>(perception.entities().at(target_id));

		const auto distance = creature.position.distance_to(target.position);
		if (distance <= MAX_DISTANCE_TO_ATTACK) {
			return AttackPresets{Actions::AttackPreset{.target_id = target_id}};
		}

		const auto direction = (creature.position - target.position).normalized();
		return AttackPresets{Actions::MovePreset{.new_coord = target.position + direction * APPROACH_DISTANCE}};
	}
} // namespace Karkinolution::Organisms::Entities::Creature::Brain::Planners::Attack
