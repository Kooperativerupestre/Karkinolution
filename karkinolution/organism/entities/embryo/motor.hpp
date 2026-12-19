#pragma once
#include <karkinolution/organism/entities/embryo/embryo.hpp>
#include <karkinolution/organism/world_interface.hpp>

namespace Karkinolution::Organisms::Entities::Embryo::Motor {
	namespace EmbryoMotor {
		void grow(Embryo &embryo);

		void run(Embryo &embryo, WorldInterface &world);
	} // namespace EmbryoMotor
} // namespace Karkinolution::Organisms::Entities::Embryo::Motor
