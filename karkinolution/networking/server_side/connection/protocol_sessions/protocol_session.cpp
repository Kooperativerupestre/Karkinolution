// Routine request and response messages use Trace because normal application flows can emit them hundreds of times,
// flooding logs with information that is usually unnecessary; Trace keeps them available for detailed logging.
#include "karkinolution/networking/server_side/connection/protocol_sessions/protocol_session.hpp"

#include "karkinolution/logger.hpp"
#include "karkinolution/networking/frame/analyzer.hpp"
#include "karkinolution/networking/frame/system/contract.hpp"
#include "karkinolution/networking/frame/system/message_interpreters/system.hpp"
#include "karkinolution/networking/frame/system/parser/parser.hpp"
#include "karkinolution/networking/frame/system/processor.hpp"
#include "karkinolution/networking/frame/world/contract.hpp"
#include "karkinolution/networking/frame/world/parser/parser.hpp"
#include "karkinolution/networking/frame/world/processor.hpp"
#include "karkinolution/networking/scope/parser.hpp"
#include "shared/core/error.hpp"
#include "shared/functional/unreachable_or_throw.hpp"

#include <cassert>
#include <format>
#include <stdexcept>
#include <string>
#include <utility>

namespace Karkinolution::Networking::ServerSide::Connection {
	// ---------------- WorldSession ----------------

	WorldSession::WorldSession(WorldLeaseInterface &&world_lease)
		: world_lease(std::move(world_lease)) {}

	void WorldSession::on_overflow_error(std::span<const std::byte> bytes) const {
		logger.log<LogLevel::Error>(std::format("Overflow error: {} (discarded bytes) + {} (request buffer size) > {} "
												"(Max frame buffer size)",
												bytes.size(),
												request_buffer.size(),
												request_buffer.MAX_BYTES));

		std::string hex_dump;

		for (const auto byte : bytes) {
			if (!hex_dump.empty()) {
				hex_dump += ' ';
			}

			hex_dump += std::format("{:02x}", std::to_integer<unsigned int>(byte));
		}

		logger.log<LogLevel::Error>(std::format("Discarded bytes: {}", hex_dump));
		throw KShared::Errors::OverflowError("Overflow of world frame buffer");
	}

	bool WorldSession::is_ready() const {
		return world_lease.has_world();
	}

	bool WorldSession::process_frames() {
		if (!is_ready()) {
			return false;
		}

		while (request_buffer.has_frame() == Frames::FrameExistence::YES) {
			const auto frame = request_buffer.pop_frame().value();

			Frames::Analyzer::must_have_type(frame,
											 Frames::World::Type::Request,
											 "The type of the frame received by WorldSession must be Request");

			auto request = Frames::World::Parser::parse_request_frame(frame);
			logger.log<LogLevel::Trace>(std::format("Processing world request {} (subtype {}, resource {})",
													request.get_id(),
													static_cast<unsigned int>(request.get_sub_type()),
													static_cast<unsigned int>(request.get_resource())));
			auto response = Frames::World::Processor::process(request, world_lease.world());
			if (!responses.add(std::move(response))) {
				logger.log<LogLevel::Warning>(std::format("Discarded world response for request {} because the "
														  "response queue is full",
														  request.get_id()));
			}
		}
		return true;
	}

	bool WorldSession::receive(std::span<const std::byte> new_bytes) {
		if (!is_ready()) {
			return false;
		}
		if (request_buffer.exceed_max_size(new_bytes.size())) {
			on_overflow_error(new_bytes);
			return false;
		}

		for (const auto byte : new_bytes) {
			request_buffer.add(byte);
		}
		const auto has_processed = process_frames();
		assert(has_processed);
		return true;
	}

	Frames::FrameExistence WorldSession::has_frame() const {
		return request_buffer.has_frame();
	}

	std::optional<Frames::EndOfFrame> WorldSession::get_end_of_frame(std::span<const std::byte> new_bytes) {
		return request_buffer.get_end_of_frame(new_bytes);
	}

	bool WorldSession::has_response() const {
		return !responses.empty();
	}

	std::optional<Frames::World::Models::Response::Response> WorldSession::pop_response() {
		return responses.pop_front();
	}

	// ---------------- SystemSession ----------------

	SystemSession::SystemSession(SimulationAdapter::SimulationAdapter &adapter, WorldLeaseInterface &&world_lease)
		: simulation_adapter(adapter)
		, world_lease(std::move(world_lease)) {}

	void SystemSession::on_overflow_error(std::span<const std::byte> bytes) const {
		logger.log<LogLevel::Error>(std::format("Overflow error: {} (discarded bytes) + {} (request buffer size) > {} "
												"(Max frame buffer size)",
												bytes.size(),
												request_buffer.size(),
												request_buffer.MAX_BYTES));

		std::string hex_dump;

		for (const auto byte : bytes) {
			if (!hex_dump.empty()) {
				hex_dump += ' ';
			}

			hex_dump += std::format("{:02x}", std::to_integer<unsigned int>(byte));
		}

		logger.log<LogLevel::Error>(std::format("Discarded bytes: {}", hex_dump));
		throw KShared::Errors::OverflowError("Overflow of system frame buffer");
	}

	void SystemSession::process_frames() {
		while (request_buffer.has_frame() == Frames::FrameExistence::YES) {
			const auto frame = request_buffer.pop_frame().value();

			Frames::Analyzer::must_have_type(frame,
											 Frames::System::Type::Request,
											 "The type of the frame received by SystemSession must be Request");

			const auto request = Frames::System::Parser::parse_system_call_frame(frame);

			if (request.get_sub_type() == Frames::System::SystemCallSubTypes::HANDSHAKE) {
				if (request.get_payload().size()
					!= Frames::System::MessageInterpreters::Request::SRI::Layout::Handshake::TOTAL_SIZE) {
					throw KShared::Errors::SimulationError("A system handshake must contain exactly one client ID");
				}

				const auto received_client_id =
					Frames::System::MessageInterpreters::Request::DSI::get_handshake(request.get_payload());
				// Tests need handshake logs at Debug to quickly trace client-connection pairs.
				if (has_receive_handshake) {
					if (received_client_id != client_id.value()) {
						throw KShared::Errors::SimulationError(
							std::format("Connection {} received a handshake from client id {} but "
										"is connected to client id {}",
										simulation_adapter.get_connection_id(),
										received_client_id,
										client_id.value()));
					}
					logger.log<LogLevel::Debug>(
						std::format("Connection {} received a repeated handshake from client id {}",
									simulation_adapter.get_connection_id(),
									received_client_id));
				} else {
					logger.log<LogLevel::Debug>(
						std::format("Connection {} received the first handshake from client id {} "
									"and is now connected to it",
									simulation_adapter.get_connection_id(),
									received_client_id));
					client_id             = received_client_id;
					has_receive_handshake = true;
				}
			} else if (!has_receive_handshake) {
				throw KShared::Errors::SimulationError("The first system call from a client must be a handshake");
			} else {
				logger.log<LogLevel::Trace>(std::format("Received system call {} (subtype {}) on connection {}",
														request.get_id(),
														static_cast<unsigned int>(request.get_sub_type()),
														simulation_adapter.get_connection_id()));
			}
			auto response = Frames::System::Processor::process(request, simulation_adapter, world_lease);
			if (!responses.add(std::move(response))) {
				logger.log<LogLevel::Warning>(
					std::format("Connection {} discarded system response for call {} because the "
								"response queue is full",
								simulation_adapter.get_connection_id(),
								request.get_id()));
			}
		}
	}

	ConnectionId SystemSession::get_connection_id() const {
		return simulation_adapter.get_connection_id();
	}

	const std::optional<KShared::Core::Id::BaseIdType> &SystemSession::get_client_id() const {
		return client_id;
	}

	void SystemSession::receive(std::span<const std::byte> bytes) {
		if (request_buffer.exceed_max_size(bytes.size())) {
			on_overflow_error(bytes);
			return;
		}

		for (const auto byte : bytes) {
			request_buffer.add(byte);
		}
		process_frames();
	}

	Frames::FrameExistence SystemSession::has_frame() const {
		return request_buffer.has_frame();
	}

	std::optional<Frames::EndOfFrame> SystemSession::get_end_of_frame(std::span<const std::byte> new_bytes) {
		return request_buffer.get_end_of_frame(new_bytes);
	}

	bool SystemSession::has_response() const {
		return !responses.empty();
	}

	std::optional<Frames::System::Models::Response::Response> SystemSession::pop_response() {
		return responses.pop_front();
	}

	// ---------------- SessionManager ----------------

	SessionManager::SessionManager(SimulationAdapter::SimulationAdapter &simulation_adapter, WorldSlot &world_slot)
		: world_session(WorldLeaseInterface(world_slot))
		, system_session(simulation_adapter, WorldLeaseInterface(world_slot)) {}

	bool SessionManager::receive_on_current_scoped_session(std::span<const std::byte> bytes) {
		if (!current_scope) {
			return false;
		}

		switch (current_scope.value()) {
			case Scope::Scope::SERVER:
				system_session.receive(bytes);
				return true;
			case Scope::Scope::WORLD:
				if (!world_session.is_ready()) {
					throw std::runtime_error("World scope received before world acquisition");
				}
				return world_session.receive(bytes);
		}
		KShared::Functional::unreachable_or_throw();
	}

	std::optional<Frames::EndOfFrame>
	SessionManager::get_end_of_frame_on_current_scoped_session(std::span<const std::byte> bytes) {
		if (!current_scope) {
			return std::nullopt;
		}

		switch (current_scope.value()) {
			case Scope::Scope::SERVER:
				return system_session.get_end_of_frame(bytes);
			case Scope::Scope::WORLD:
				return world_session.get_end_of_frame(bytes);
		}
		KShared::Functional::unreachable_or_throw();
	}

	Frames::FrameExistence SessionManager::has_frame_on_current_scoped_session() const {
		switch (current_scope.value()) {
			case Scope::Scope::SERVER:
				return system_session.has_frame();
			case Scope::Scope::WORLD:
				return world_session.has_frame();
		}
		KShared::Functional::unreachable_or_throw();
	}

	void SessionManager::process_bytes(std::span<const std::byte> bytes) {
		if (bytes.empty()) {
			return;
		}

		if (!current_scope) {
			current_scope = Scope::Parser::get_type(bytes[0]);
			logger.log<LogLevel::Trace>(std::format("Connection {} routing {} frame",
													system_session.get_connection_id(),
													current_scope == Scope::Scope::SERVER ? "system" : "world"));
			bytes = bytes.subspan(1);
			if (bytes.empty()) {
				return;
			}
		}

		const auto end_of_frame = get_end_of_frame_on_current_scoped_session(bytes);
		if (!end_of_frame) {
			receive_on_current_scoped_session(bytes);
			if (has_frame_on_current_scoped_session() == Frames::FrameExistence::YES) {
				current_scope.reset();
			}
			return;
		}

		if (end_of_frame->place == Frames::PlacesOfEndOfFrame::BUFFER) {
			current_scope.reset();
			process_bytes(bytes);
			return;
		}

		receive_on_current_scoped_session(bytes.first(end_of_frame->index));
		current_scope.reset();
		if (end_of_frame->index < bytes.size()) {
			process_bytes(bytes.subspan(end_of_frame->index));
		}
	}

	void SessionManager::receive(std::span<const std::byte> bytes) {
		process_bytes(bytes);
	}

	bool SessionManager::has_response() const {
		return system_session.has_response() || world_session.has_response();
	}

	const std::optional<KShared::Core::Id::BaseIdType> &SessionManager::get_client_id() const {
		return system_session.get_client_id();
	}

	SessionManager::Response SessionManager::pop_response() {
		if (system_session.has_response()) {
			return system_session.pop_response().value();
		}
		if (world_session.has_response()) {
			return world_session.pop_response().value();
		}
		throw std::runtime_error("SessionManager response queue is empty");
	}
} // namespace Karkinolution::Networking::ServerSide::Connection
