

#include "karkinolution/organism/world_interface.hpp"

#include <karkinolution/organism/entities/corpse/corpse.hpp>
#include <karkinolution/organism/entities/corpse/motor.hpp>
#include <karkinolution/organism/registry.hpp>

namespace Karkinolution::Organisms::Entities::Corpse::Motor {

	void run(Karkinolution::Organisms::Entities::Corpse::Corpse &corpse, WorldInterface &world) {
		corpse.raw_meat.value *= 0.1;

		if (corpse.ready_to_disapear()) {
			world.on_corpse_expiration(corpse.build_id());
		}
	}

} // namespace Karkinolution::Organisms::Entities::Corpse::Motor
