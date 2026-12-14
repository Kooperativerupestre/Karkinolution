#pragma once

#include "karkinolution/networking/client_side/interpreters/concepts.hpp"
#include "karkinolution/networking/client_side/interpreters/world.hpp"
#include "karkinolution/networking/client_side/world/world.hpp"

namespace Karkinolution::Networking::ClientSide::World::Commanders::World {
	template <CanRequestWorldScope T> void tick_world(T &client, ClientSide::World::World &world) {
		Interpreters::World::tick_world(client);
		world.sync(client);
	}
} // namespace Karkinolution::Networking::ClientSide::World::Commanders::World
