#pragma once

#include "karkinolution/global_aliasses.hpp"
#include "karkinolution/networking/asio_types.hpp"
#include "karkinolution/networking/connection_id.hpp"
#include "karkinolution/networking/port.hpp"
#include "karkinolution/networking/server_side/connection/connection.hpp"
#include "karkinolution/networking/server_side/connection/connections_manager.hpp"
#include "karkinolution/networking/server_side/connection/simulation_adapter/simulation_adapter.hpp"
#include "karkinolution/networking/server_side/simulation/simulation.hpp"
#include "karkinolution/world/world.hpp"
#include "karkinolution/world/world_storage.hpp"
#include "shared/core/error.hpp"
#include "shared/core/id.hpp"

#include <asio/io_context.hpp>
#include <asio/ip/tcp.hpp>
#include <asio/signal_set.hpp>
#include <atomic>

namespace Karkinolution::Networking::ServerSide::Server {
	class Server {
		public:

			Server(IoContext &io_context, Port port, Karkinolution::World::WorldStorage &w);

			~Server();
			void stop();

		private:

			std::atomic<ConnectionId>           next_connection_id;
			void                                accept();
			Karkinolution::World::WorldStorage &world_storage_;
			Simulation::Simulation              simulation_;
			Acceptor                            acceptor_;
			IoContext                          &io_context;
			Connection::ConnectionsManager      connections;
			asio::signal_set                    signals_;
	};
} // namespace Karkinolution::Networking::ServerSide::Server
