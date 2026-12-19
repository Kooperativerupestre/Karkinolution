#pragma once

#include "karkinolution/organism/world_interface.hpp"

#include <karkinolution/organism/entities/corpse/corpse.hpp>

namespace Karkinolution {
	namespace Organisms {
		namespace Entities {
			namespace Corpse {

				namespace Motor {
					void run(Corpse &corpse, WorldInterface &world);
				} // namespace Motor
			} // namespace Corpse
		} // namespace Entities
	} // namespace Organisms
} // namespace Karkinolution
