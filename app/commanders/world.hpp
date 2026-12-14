#pragma once

#include "app/commanders/concepts.hpp"
#include "app/logger.hpp"
#include "karkinolution/networking/client_side/world/commanders/world.hpp"

#include <app/aliases.hpp>

namespace KApp::Commanders::World {
	template <CanHandleConnectionsAndRequestWorld T> void tick_world(T &client, KApp::World &world) {
		if (!client.is_connected()) {
			app_logger.log<LogLevel::Error>("The client should be connected to call Commanders::World::tick_world");
		}

		Karkinolution::Networking::ClientSide::World::Commanders::World::tick_world(client, world);
	}
} // namespace KApp::Commanders::World
