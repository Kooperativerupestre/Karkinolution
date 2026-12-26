#pragma once

#include "karkinolution/organism/entities/creature/brain/brain.hpp"

#include <karkinolution/organism/entities/creature/brain/perception/perception.hpp>

namespace Karkinolution {
	namespace Organisms {
		namespace Entities {
			namespace Creature {
				namespace Brain {
					namespace Physiology {
						bool should_stop_intent(const Brain &brain, const Perception::Perception &perception);
					} // namespace Physiology
				} // namespace Brain
			} // namespace Creature
		} // namespace Entities
	} // namespace Organisms
} // namespace Karkinolution