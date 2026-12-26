#include "karkinolution/organism/entities/creature/brain/brain.hpp"
#include "shared/functional/k_random.hpp"

#include <cassert>
#include <karkinolution/organism/entities/creature/brain/perception/perception.hpp>
#include <karkinolution/organism/entities/creature/brain/physiology.hpp>
#include <random>

namespace Karkinolution {
	namespace Organisms {
		namespace Entities {
			namespace Creature {
				namespace Brain {
					bool Physiology::should_stop_intent(const Brain                  &brain,
														const Perception::Perception &perception,
														std::mt19937_64              &engine_ref) {
						const auto intent = brain.intent;

						if (intent.type == Intents::Types::FIND_FOOD) {
							if (intent.time > 7) {
								return true;
							}
						} else if (intent.type == Intents::Types::NOTHING) {
							return KShared::Functional::KRandom::choice_bool(engine_ref, 0.1f + intent.time * 0.05);
						} else if (intent.type == Intents::Types::ATTACK) {
							if (!perception.exists(std::get<Intents::Extras::Attack>(brain.extra).target_creature_id)) {
								return true;
							} else if (intent.time > 10) {
								return true;
							}
						}
						return false;
					}
				} // namespace Brain
			} // namespace Creature
		} // namespace Entities
	} // namespace Organisms
} // namespace Karkinolution