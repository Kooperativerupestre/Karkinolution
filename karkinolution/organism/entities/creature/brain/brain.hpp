#pragma once
#include "shared/core/error.hpp"

#include <karkinolution/organism/entities/creature/brain/intents.hpp>
#include <karkinolution/organism/entities/identity.hpp>
#include <karkinolution/organism/internal_aliases.hpp>
#include <optional>
#include <utility>
#include <variant>

namespace Karkinolution::Organisms::Entities::Creature {
	namespace Brain {

		struct AttackedEvent {
				EntityId attacker_id;
				float    damage;
		};

		class Brain {
			public:

				Brain();

				std::optional<AttackedEvent> last_attack = std::nullopt;
				NormalizedValue<float>       sociability;

				Intents::Intent intent = Intents::Intent{.time = 0, .type = Intents::Types::NOTHING};


				Intents::Extras::Generic extra = Intents::Extras::Nothing{};
		};
	} // namespace Brain

} // namespace Karkinolution::Organisms::Entities::Creature