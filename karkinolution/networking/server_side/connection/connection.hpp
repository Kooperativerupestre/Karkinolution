#pragma once

#include "shared/core/id.hpp"
#include "shared/ownership/unique_gift.hpp"

#include <functional>
#include <karkinolution/global_aliasses.hpp>
#include <karkinolution/networking/asio_types.hpp>
#include <karkinolution/networking/connection_id.hpp>
#include <karkinolution/networking/response_queue.hpp>
#include <karkinolution/networking/server_side/connection/protocol_sessions/protocol_session.hpp>
#include <karkinolution/networking/server_side/connection/simulation_adapter/simulation_adapter.hpp>
#include <karkinolution/networking/server_side/simulation/simulation.hpp>
#include <karkinolution/world/world.hpp>
#include <memory>
#include <optional>
#include <vector>

namespace Karkinolution::Networking::ServerSide::Connection {
	struct SendingState {
		public:

			bool is_sending = false;

			std::vector<std::byte> bytes;
	};

	using FinishedCallback = std::function<void(ConnectionId)>;

	struct ConnectionPreset {
			Socket                  socket;
			ConnectionId            id;
			Simulation::Simulation &simulation;
	};

	class Connection : public std::enable_shared_from_this<Connection> {
		public:

			Connection(Socket                  socket,
					   Simulation::Simulation &simulation,
					   ConnectionId            id,
					   FinishedCallback      &&on_finished_callback);

			void
			start(); // Call only after shared ownership is established and the connection is in ConnectionsManager.
			void close();

			ConnectionId get_id() const {
				return id;
			}


		private:

			void receive();
			void send_next();
			void finish(); // Internal implementation of close.
			void send(const std::vector<std::byte> &bytes);
			void on_error(const std::string &error_message);


			ConnectionId                                               id;
			SimulationAdapter::SimulationAdapter                       simulation_adapter;
			std::optional<KShared::Ownership::GiftLease<World::World>> world_ = std::nullopt;
			void                                                       clear_sending_state();

			SessionManager protocol_session;
			Socket         socket_;

			std::array<std::byte, RESPONSE_QUEUE_MAX_SIZE> temporary_requests;
			SendingState                                   sending_state;
			FinishedCallback                               on_finished_;
	};
} // namespace Karkinolution::Networking::ServerSide::Connection
