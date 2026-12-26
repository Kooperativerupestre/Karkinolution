#pragma once

#include <concepts>
#include <cstdint>
#include <karkinolution/organism/entities/identity.hpp>
#include <shared/core/error.hpp>
#include <shared/math/physic/vec/model.hpp>
#include <utility>
#include <variant>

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

	namespace Extras {
		struct Attack {
				EntityId target_creature_id;
		};

		struct Nothing {
				Vec2 target{};
		};

		struct FindFood {};

		static_assert(std::default_initializable<Nothing>);
		static_assert(std::default_initializable<FindFood>);

		using Generic = std::variant<Intents::Extras::Attack, Intents::Extras::FindFood, Intents::Extras::Nothing>;

		inline void validate_intent_and_extra(Intents::Types intent_type, const Generic &extra) {
			if (std::holds_alternative<Intents::Extras::Attack>(extra) && intent_type != Intents::Types::ATTACK) {
				throw KShared::Errors::SimulationError{
					"Invalid combination of Attack intent extra with intent type that is not Attack"};
			} else if (std::holds_alternative<Intents::Extras::Nothing>(extra)
					   && intent_type != Intents::Types::NOTHING) {
				throw KShared::Errors::SimulationError{
					"Invalid combination of Nothing intent extra with intent type that is not Nothing"};
			} else if (std::holds_alternative<Intents::Extras::FindFood>(extra)
					   && intent_type != Intents::Types::FIND_FOOD) {
				throw KShared::Errors::SimulationError{
					"Invalid combination of FindFood intent extra with intent type that is not FindFood"};
			}
			std::unreachable();
		}

		inline Types get_type(const Generic &extra) {
			if (std::holds_alternative<Attack>(extra)) {
				return Types::ATTACK;
			} else if (std::holds_alternative<FindFood>(extra)) {
				return Types::FIND_FOOD;

			} else if (std::holds_alternative<Nothing>(extra)) {
				return Types::NOTHING;
			}
			std::unreachable();
		}

		inline Generic decay_to_generic(const Attack &attack) {
			return Generic{attack};
		}

		inline Generic decay_to_generic(const Nothing &nothing) {
			return Generic{nothing};
		}

		inline Generic decay_to_generic(const FindFood &find_food) {
			return Generic{find_food};
		}

		inline Generic decay_to_generic(const std::variant<FindFood, Nothing> &extra) {
			if (std::holds_alternative<FindFood>(extra)) {
				return Generic{std::get<FindFood>(extra)};
			} else if (std::holds_alternative<Nothing>(extra)) {
				return Generic{std::get<Nothing>(extra)};
			}
			std::unreachable();
		}

		inline Generic decay_to_generic(const std::variant<Nothing, FindFood> &extra) {
			if (std::holds_alternative<FindFood>(extra)) {
				return Generic{std::get<FindFood>(extra)};
			} else if (std::holds_alternative<Nothing>(extra)) {
				return Generic{std::get<Nothing>(extra)};
			}
			std::unreachable();
		}
	} // namespace Extras

} // namespace Karkinolution::Organisms::Entities::Creature::Brain::Intents
