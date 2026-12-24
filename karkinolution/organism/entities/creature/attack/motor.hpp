#pragma once
#include <karkinolution/organism/entities/creature/attack/physiology.hpp>
#include <karkinolution/organism/entities/creature/creature.hpp>
#include <karkinolution/organism/values.hpp>
#include <karkinolution/organism/world_interface.hpp>

namespace Karkinolution::Organisms::Entities::Creature::Attack::Motor {
	namespace AttackMotor {
		Karkinolution::Organisms::Damage
		attack(const Creature &attacker, Creature &target, Karkinolution::Organisms::WorldInterface &world_interface);
	} // namespace AttackMotor
} // namespace Karkinolution::Organisms::Entities::Creature::Attack::Motor
