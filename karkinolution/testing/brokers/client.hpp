#pragma once

#include "karkinolution/networking/client_side/client/abstract_session.hpp"
#include "karkinolution/networking/client_side/client/client.hpp"
#include "karkinolution/networking/client_side/client/protocol/events_queue.hpp"
#include "karkinolution/networking/client_side/client/protocol_session.hpp"
#include "karkinolution/networking/connection_id.hpp"
#include "karkinolution/networking/frame/world/core_aliases.hpp"
#include "karkinolution/networking/scope/layout.hpp"

#include <optional>

namespace Karkinolution::Testing::Brokers::Networking {
	class ClientAccess {
		public:

			static Karkinolution::Networking::ClientSide::SendingState &
			sending_state(Karkinolution::Networking::ClientSide::Client::Client &client) {
				return client.sending_state;
			}

			static Karkinolution::Networking::ClientSide::Protocol::SessionManager &
			session(Karkinolution::Networking::ClientSide::Client::Client &client) {
				return client.session;
			}

			static std::optional<Karkinolution::Networking::ConnectionId> &
			connection_id(Karkinolution::Networking::ClientSide::Client::Client &client) {
				return client.connection_id;
			}

			static void reset(Karkinolution::Networking::ClientSide::Client::Client &client) {
				client.reset();
			}

			static const Karkinolution::Networking::ClientSide::Protocol::ReceivingFrameScopeState &
			receiving_frame_state(const Karkinolution::Networking::ClientSide::Protocol::SessionManager &manager) {
				return manager.receiving_frame_state;
			}

			static Karkinolution::Networking::ClientSide::Protocol::SimulationSessions &
			simulation_sessions(Karkinolution::Networking::ClientSide::Protocol::SessionManager &manager) {
				return manager.sessions;
			}

			static Karkinolution::Networking::ClientSide::Protocol::WorldSession &
			world_session(Karkinolution::Networking::ClientSide::Protocol::SimulationSessions &sessions) {
				return sessions.world_session;
			}

			static Karkinolution::Networking::ClientSide::Protocol::SystemSession &
			system_session(Karkinolution::Networking::ClientSide::Protocol::SimulationSessions &sessions) {
				return sessions.system_session;
			}

			static Karkinolution::Networking::ClientSide::Protocol::EventSender &
			event_sender(Karkinolution::Networking::ClientSide::Protocol::SimulationSessions &sessions) {
				return sessions.event_sender;
			}

			template <typename Response, Karkinolution::Networking::Scope::Scope scope>
			static bool incoming_responses_empty(
				const Karkinolution::Networking::ClientSide::Protocol::AbstractSession<Response, scope> &session) {
				return session.incoming_responses.empty();
			}

			template <typename Response, Karkinolution::Networking::Scope::Scope scope>
			static bool request_queue_empty(
				const Karkinolution::Networking::ClientSide::Protocol::AbstractSession<Response, scope> &session) {
				return session.requests.empty();
			}

			template <typename Response, Karkinolution::Networking::Scope::Scope scope>
			static bool has_pending_request(
				const Karkinolution::Networking::ClientSide::Protocol::AbstractSession<Response, scope> &session,
				Karkinolution::Networking::Frames::Base::RequestId                                       id) {
				return session.pendings.has_request(id);
			}
	};
} // namespace Karkinolution::Testing::Brokers::Networking
