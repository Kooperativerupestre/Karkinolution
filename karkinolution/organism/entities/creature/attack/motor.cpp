
#include <karkinolution/organism/entities/creature/attack/motor.hpp>
#include <karkinolution/organism/entities/creature/attack/physiology.hpp>
#include <karkinolution/organism/entities/creature/creature.hpp>
#include <karkinolution/organism/values.hpp>

namespace Karkinolution::Organisms::Entities::Creature::Attack::Motor {
	Karkinolution::Organisms::Damage AttackMotor::attack(const Creature                           &attacker,
														 Creature                                 &target,
														 Karkinolution::Organisms::WorldInterface &world_interface) {
		const Damage damage =
			Karkinolution::Organisms::Entities::Creature::Attack::Physiology::AttackPhysiology::calculate_damage(
				attacker);

		const float life_before_attack = target.body.vital.life.value();
		target.body.vital.life -= damage.value;
		const float effective_damage = life_before_attack - target.body.vital.life.value();
		world_interface.on_creature_attack(attacker.build_id(), target.build_id(), effective_damage);

		return damage;
	}
} // namespace Karkinolution::Organisms::Entities::Creature::Attack::Motor
