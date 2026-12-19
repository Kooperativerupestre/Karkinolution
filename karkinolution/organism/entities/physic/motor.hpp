#pragma once

#include "karkinolution/organism/entities/physic/analyzer.hpp"
#include "karkinolution/organism/world_interface.hpp"
#include "karkinolution/terrain/terrain.hpp"

namespace Karkinolution {
	namespace Organisms {
		namespace Entities {
			namespace Physic {
				namespace Motor {
					Analyzer::CanBeOutput move(EntityId id, const Vec2 &new_position, WorldInterface &world);
				} // namespace Motor
			} // namespace Physic
		} // namespace Entities
	} // namespace Organisms
} // namespace Karkinolution

namespace PhysicMotor = Karkinolution::Organisms::Entities::Physic::Motor;