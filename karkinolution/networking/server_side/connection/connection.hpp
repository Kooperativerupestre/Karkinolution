#pragma once

#include "karkinolution/world/events/event.hpp"
#include "karkinolution/world/events/queue.hpp"
#include "shared/core/id.hpp"
#include "shared/ownership/unique_gift.hpp"

#include <atomic>
#include <deque>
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

namespace Karkinolution::Testing::Brokers::Networking {
	class ConnectionAccess;
} // namespace Karkinolution::Testing::Brokers::Networking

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

	/*
	The connection gives top priority to events. Even when requests arrive, it will prioritize draining and sending all
	events before starting to process requests.

	The event-first policy can make it impossible to test pending-event clearing through network requests because those
	requests are processed only after queued events. The policy was chosen to preserve event ordering, but this tradeoff
	should be revisited if it prevents meaningful tests.
	*/
	class Connection : public std::enable_shared_from_this<Connection> {
			friend class Karkinolution::Testing::Brokers::Networking::ConnectionAccess;

		public:

			Connection(Socket                  socket,
					   Simulation::Simulation &simulation,
					   ConnectionId            id,
					   FinishedCallback      &&on_finished_callback);

			void
			start(); // Call only after shared ownership is established and the connection is in ConnectionsManager.
			void close();

			void on_world_event(); // Notification callback triggered by the world whenever an event is pushed.

			ConnectionId get_id() const {
				return id;
			}


		private:


			void drain_world_events();
			void receive();
			void send_next();
			void finish(); // Internal implementation of close.
			void send(const std::vector<std::byte> &bytes);
			void on_error(const std::string &error_message);


			ConnectionId                         id;
			SimulationAdapter::SimulationAdapter simulation_adapter;
			WorldSlot                            world_;
			void                                 clear_sending_state();

			// Nullopt means no world generation has been observed yet.
			std::optional<std::uint64_t> seen_world_generation_ = std::nullopt;
			SessionManager               protocol_session;
			Socket                       socket_;

			std::atomic<bool> wake_peding_{
				false}; // Tracks whether the connection is already scheduled/awake to drain events.

			std::array<std::byte, RESPONSE_QUEUE_MAX_SIZE> temporary_requests;
			SendingState                                   sending_state;
			FinishedCallback                               on_finished_;
			std::deque<Karkinolution::World::Events::Entry>
				pending_events; // Events that still remain to be sent by the connection.

			void sync_world_subscription();
	};
} // namespace Karkinolution::Networking::ServerSide::Connection
