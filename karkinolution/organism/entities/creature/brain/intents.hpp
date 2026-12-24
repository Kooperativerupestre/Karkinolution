#pragma once

#include <cstdint>

namespace Karkinolution::Organisms::Entities::Creature::Brain::Intents {

	enum class Types {
		FIND_FOOD,
		ATTACK,
		NOTHING
	};

	struct Intent {
			uint32_t time;
			Types    type;
	};

} // namespace Karkinolution::Organisms::Entities::Creature::Brain::Intents
