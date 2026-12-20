#pragma once

#include "karkinolution/networking/server_side/connection/connection.hpp"
#include "karkinolution/world/events/queue.hpp"

#include <deque>
#include <stdexcept>

namespace Karkinolution::Testing::Brokers::Networking {
	class ConnectionAccess {
		public:

			static Karkinolution::World::World &
			get_world(Karkinolution::Networking::ServerSide::Connection::Connection &connection) {
				if (!connection.world_.world) {
					throw std::logic_error("Connection has no attached world");
				}
				return connection.world_.world->get();
			}

			static std::deque<Karkinolution::World::Events::Entry> &
			get_pending_events(Karkinolution::Networking::ServerSide::Connection::Connection &connection) {
				return connection.pending_events;
			}

			static void drain_world_events(Karkinolution::Networking::ServerSide::Connection::Connection &connection) {
				connection.drain_world_events();
			}
	};
} // namespace Karkinolution::Testing::Brokers::Networking
