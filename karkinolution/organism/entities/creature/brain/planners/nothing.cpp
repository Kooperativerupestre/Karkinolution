#include "karkinolution/organism/entities/creature/brain/planners/nothing.hpp"

#include "karkinolution/organism/entities/creature/actions/presets.hpp"
#include "karkinolution/organism/entities/creature/brain/brain.hpp"
#include "karkinolution/organism/entities/creature/brain/instincts/movement.hpp"
#include "shared/math/physic/vec/model.hpp"

#include <karkinolution/organism/entities/creature/brain/intents.hpp>
#include <shared/functional/k_random.hpp>
#include <variant>

namespace Karkinolution::Organisms::Entities::Creature::Brain::Planners::Nothing {
	NothingPresets plan(std::mt19937_64 &engine, const Creature &creature, const Perception::Perception &perception) {
		const auto target       = std::get<Intents::Extras::Nothing>(creature.brain.extra).target;
		bool const want_to_move = KShared::Functional::KRandom::choice_bool(engine, 0.5, 0.5);

		if (want_to_move) {
			const Vec2 new_coord = Instincts::Movement::get_best_next_move_to_reach(creature, target, perception);
			return NothingPresets{Actions::MovePreset{.new_coord = new_coord}};
		}

		return NothingPresets{std::monostate()};
	}
} // namespace Karkinolution::Organisms::Entities::Creature::Brain::Planners::Nothing
