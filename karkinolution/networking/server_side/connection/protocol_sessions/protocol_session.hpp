#pragma once

#include "karkinolution/networking/connection_id.hpp"
#include "karkinolution/networking/frame/frame_accumulator.hpp"
#include "karkinolution/networking/frame/system/models.hpp"
#include "karkinolution/networking/frame/world/models.hpp"
#include "karkinolution/networking/scope/layout.hpp"
#include "karkinolution/networking/server_side/connection/protocol_sessions/response_queue.hpp"
#include "karkinolution/networking/server_side/connection/simulation_adapter/simulation_adapter.hpp"
#include "karkinolution/networking/server_side/connection/world_lease_interface.hpp"
#include "karkinolution/networking/server_side/connection/world_slot.hpp"
#include "shared/core/id.hpp"

#include <cstddef>
#include <optional>
#include <span>
#include <variant>

namespace Karkinolution::Networking::ServerSide::Connection {
	class WorldSession {
		private:

			WorldLeaseInterface world_lease;

			ResponseQueue<Frames::World::Models::Response::Response> responses;
			Frames::FrameAccumulator<Scope::Scope::WORLD>            request_buffer;

			[[noreturn]] void on_overflow_error(std::span<const std::byte> bytes) const;
			bool              process_frames();

		public:

			WorldSession(WorldLeaseInterface &&world_lease);

			bool is_ready() const;
			bool receive(std::span<const std::byte> new_bytes);

			Frames::FrameExistence            has_frame() const;
			std::optional<Frames::EndOfFrame> get_end_of_frame(std::span<const std::byte> new_bytes);

			bool                                                     has_response() const;
			std::optional<Frames::World::Models::Response::Response> pop_response();
	};

	class SystemSession {
		private:

			SimulationAdapter::SimulationAdapter &simulation_adapter;

			ResponseQueue<Frames::System::Models::Response::Response> responses;
			Frames::FrameAccumulator<Scope::Scope::SERVER>            request_buffer;
			bool                                                      has_receive_handshake = false;
			// Retaining the client ID makes request/response tracing possible during debugging.
			std::optional<KShared::Core::Id::BaseIdType> client_id;
			WorldLeaseInterface                          world_lease;

			[[noreturn]] void on_overflow_error(std::span<const std::byte> bytes) const;
			void              process_frames();

		public:

			SystemSession(SimulationAdapter::SimulationAdapter &adapter, WorldLeaseInterface &&world_lease);

			ConnectionId get_connection_id() const;

			// No value means that this connection has not completed its first client handshake.
			const std::optional<KShared::Core::Id::BaseIdType> &get_client_id() const;

			void receive(std::span<const std::byte> bytes);

			Frames::FrameExistence            has_frame() const;
			std::optional<Frames::EndOfFrame> get_end_of_frame(std::span<const std::byte> new_bytes);

			bool                                                      has_response() const;
			std::optional<Frames::System::Models::Response::Response> pop_response();
	};

	class SessionManager {
		private:

			WorldSession                world_session;
			SystemSession               system_session;
			std::optional<Scope::Scope> current_scope;

			bool receive_on_current_scoped_session(std::span<const std::byte> bytes);
			std::optional<Frames::EndOfFrame>
								   get_end_of_frame_on_current_scoped_session(std::span<const std::byte> bytes);
			Frames::FrameExistence has_frame_on_current_scoped_session() const;
			void                   process_bytes(std::span<const std::byte> bytes);

		public:

			using Response =
				std::variant<Frames::System::Models::Response::Response, Frames::World::Models::Response::Response>;

			SessionManager(SimulationAdapter::SimulationAdapter &simulation_adapter, WorldSlot &world_slot);

			void receive(std::span<const std::byte> bytes);

			bool has_response() const;

			// No value means that the session has not received a valid first handshake.
			const std::optional<KShared::Core::Id::BaseIdType> &get_client_id() const;

			Response pop_response();
	};
} // namespace Karkinolution::Networking::ServerSide::Connection
