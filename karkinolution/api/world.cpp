#include <karkinolution/api/world.hpp>
#include <karkinolution/lifecycle/lifecycle.hpp>

namespace Karkinolution {
	namespace API {
		void World::tick(Karkinolution::World::World &world) {
			Lifecycle::run(world);
		}
	} // namespace API
} // namespace Karkinolution