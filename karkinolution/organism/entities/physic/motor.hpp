#pragma once

#include "karkinolution/organism/entities/physic/analyzer.hpp"
#include "karkinolution/organism/world_interface.hpp"
#include "karkinolution/terrain/terrain.hpp"

namespace Karkinolution {
	namespace Organisms {
		namespace Entities {
			namespace Physics {
				class Motor {
					private:

						WorldInterface &world;

					public:

						Motor(WorldInterface &world)
							: world(world) {}

						Analyzer::CanBeOutput move(EntityId id, const Vec2 &new_position, const Analyzer &analyzer);
				};

				// namespace Motor
			} // namespace Physics
		} // namespace Entities
	} // namespace Organisms
} // namespace Karkinolution
