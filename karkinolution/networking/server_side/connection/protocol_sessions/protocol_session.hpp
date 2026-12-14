// Routine request and response messages use Trace because normal application flows can emit them hundreds of times,
// flooding logs with information that is usually unnecessary; Trace keeps them available for detailed logging.
#pragma once
#include "karkinolution/logger.hpp"
#include "karkinolution/networking/frame/analyzer.hpp"
#include "karkinolution/networking/frame/frame_accumulator.hpp"
#include "karkinolution/networking/frame/system/contract.hpp"
#include "karkinolution/networking/frame/system/core_aliases.hpp"
#include "karkinolution/networking/frame/system/message_interpreters/system.hpp"
#include "karkinolution/networking/frame/system/models.hpp"
#include "karkinolution/networking/frame/system/parser/parser.hpp"
#include "karkinolution/networking/frame/world/contract.hpp"
#include "karkinolution/networking/frame/world/models.hpp"
#include "karkinolution/networking/frame/world/parser/parser.hpp"
#include "karkinolution/networking/scope/layout.hpp"
#include "karkinolution/networking/scope/parser.hpp"
#include "karkinolution/networking/server_side/connection/protocol_sessions/response_queue.hpp"
#include "karkinolution/networking/server_side/connection/simulation_adapter/simulation_adapter.hpp"
#include "karkinolution/world/world.hpp"
#include "shared/core/error.hpp"
#include "shared/functional/unreachable_or_throw.hpp"
#include "shared/ownership/unique_gift.hpp"

#include <cassert>
#include <cstddef>
#include <format>
#include <karkinolution/networking/frame/system/processor.hpp>
#include <karkinolution/networking/frame/world/processor.hpp>
#include <karkinolution/networking/server_side/connection/world_lease_interface.hpp>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

namespace Karkinolution {
	namespace Networking {
		namespace ServerSide {
			namespace Connection {

				class WorldSession {
					private:

						WorldLeaseInterface world_lease;

						ResponseQueue<Frames::World::Models::Response::Response> responses;
						Frames::FrameAccumulator<Scope::Scope::WORLD>            request_buffer;

						[[noreturn]] void on_overflow_error(std::span<const std::byte> bytes) const {
							logger.log<LogLevel::Error>(
								std::format("Overflow error: {} (discarded bytes) + {} (request buffer size) > {} (Max "
											"frame buffer size)",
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

					public:

						bool is_ready() const {
							return world_lease.has_world();
						}

					private:

						bool process_frames() {
							if (!is_ready()) {
								return false;
							}

							while (request_buffer.has_frame() == Frames::FrameExistence::YES) {
								const auto frame = request_buffer.pop_frame().value();


								Frames::Analyzer::must_have_type(
									frame,
									Frames::World::Type::Request,
									"The type of the frame received by WorldSession must be Request");

								auto request = Frames::World::Parser::parse_request_frame(frame);
								logger.log<LogLevel::Trace>(
									std::format("Processing world request {} (subtype {}, resource {})",
												request.get_id(),
												static_cast<unsigned int>(request.get_sub_type()),
												static_cast<unsigned int>(request.get_resource())));
								auto response =
									Frames::World::Processor::process(request, world_lease.get().value().get());
								if (!responses.add(std::move(response))) {
									logger.log<LogLevel::Warning>(std::format(
										"Discarded world response for request {} because the response queue "
										"is full",
										request.get_id()));
								}
							}
							return true;
						}


					public:

						WorldSession(WorldLeaseInterface &&world_lease)
							: world_lease(std::move(world_lease)) {}

						bool receive(std::span<const std::byte> new_bytes) {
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

						Frames::FrameExistence has_frame() const {
							return request_buffer.has_frame();
						}

						std::optional<Frames::EndOfFrame> get_end_of_frame(std::span<const std::byte> new_bytes) {
							return request_buffer.get_end_of_frame(new_bytes);
						}

						bool has_response() const {
							return !responses.empty();
						}

						std::optional<Frames::World::Models::Response::Response> pop_response() {
							return responses.pop_front();
						}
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

						void on_overflow_error(std::span<const std::byte> bytes) const {
							logger.log<LogLevel::Error>(
								std::format("Overflow error: {} (discarded bytes) + {} (request buffer size) > {} (Max "
											"frame buffer size)",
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

						void process_frames() {
							while (request_buffer.has_frame() == Frames::FrameExistence::YES) {
								const auto frame = request_buffer.pop_frame().value();

								Frames::Analyzer::must_have_type(
									frame,
									Frames::System::Type::Request,
									"The type of the frame received by SystemSession must be Request");

								const auto request = Frames::System::Parser::parse_system_call_frame(frame);

								if (request.get_sub_type() == Frames::System::SystemCallSubTypes::HANDSHAKE) {
									if (request.get_payload().size()
										!= Frames::System::MessageInterpreters::Request::SRI::Layout::Handshake::
											TOTAL_SIZE) {
										throw KShared::Errors::SimulationError(
											"A system handshake must contain exactly one client ID");
									}

									const auto received_client_id =
										Frames::System::MessageInterpreters::Request::DSI::get_handshake(
											request.get_payload());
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
									throw KShared::Errors::SimulationError(
										"The first system call from a client must be a handshake");
								} else {
									logger.log<LogLevel::Trace>(
										std::format("Received system call {} (subtype {}) on connection {}",
													request.get_id(),
													static_cast<unsigned int>(request.get_sub_type()),
													simulation_adapter.get_connection_id()));
								}
								auto response =
									Frames::System::Processor::process(request, simulation_adapter, world_lease.get());
								if (!responses.add(std::move(response))) {
									logger.log<LogLevel::Warning>(
										std::format("Connection {} discarded system response for call {} because the "
													"response queue is full",
													simulation_adapter.get_connection_id(),
													request.get_id()));
								}
							}
						}

					public:

						SystemSession(SimulationAdapter::SimulationAdapter &adapter, WorldLeaseInterface &&world_lease)
							: simulation_adapter(adapter)
							, world_lease(std::move(world_lease)) {}

						auto get_connection_id() const {
							return simulation_adapter.get_connection_id();
						}

						// No value means that this connection has not completed its first client handshake.
						const std::optional<KShared::Core::Id::BaseIdType> &get_client_id() const {
							return client_id;
						}

						void receive(std::span<const std::byte> bytes) {
							if (request_buffer.exceed_max_size(bytes.size())) {
								on_overflow_error(bytes);
								return;
							}

							for (const auto byte : bytes) {
								request_buffer.add(byte);
							}
							process_frames();
						}

						Frames::FrameExistence has_frame() const {
							return request_buffer.has_frame();
						}

						std::optional<Frames::EndOfFrame> get_end_of_frame(std::span<const std::byte> new_bytes) {
							return request_buffer.get_end_of_frame(new_bytes);
						}

						bool has_response() const {
							return !responses.empty();
						}

						std::optional<Frames::System::Models::Response::Response> pop_response() {
							return responses.pop_front();
						}
				};

				class SessionManager {
					private:

						WorldSession                world_session;
						SystemSession               system_session;
						std::optional<Scope::Scope> current_scope;

						bool receive_on_current_scoped_session(std::span<const std::byte> bytes) {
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
						get_end_of_frame_on_current_scoped_session(std::span<const std::byte> bytes) {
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

						Frames::FrameExistence has_frame_on_current_scoped_session() const {
							switch (current_scope.value()) {
								case Scope::Scope::SERVER:
									return system_session.has_frame();
								case Scope::Scope::WORLD:
									return world_session.has_frame();
							}
							KShared::Functional::unreachable_or_throw();
						}

						void process_bytes(std::span<const std::byte> bytes) {
							if (bytes.empty()) {
								return;
							}

							if (!current_scope) {
								current_scope = Scope::Parser::get_type(bytes[0]);
								logger.log<LogLevel::Trace>(
									std::format("Connection {} routing {} frame",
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

					public:

						using Response = std::variant<Frames::System::Models::Response::Response,
													  Frames::World::Models::Response::Response>;

						SessionManager(SimulationAdapter::SimulationAdapter                       &simulation_adapter,
									   std::optional<KShared::Ownership::GiftLease<World::World>> &world_lease)
							: world_session(WorldLeaseInterface(world_lease))
							, system_session(simulation_adapter, WorldLeaseInterface(world_lease)) {}

						void receive(std::span<const std::byte> bytes) {
							process_bytes(bytes);
						}

						bool has_response() const {
							return system_session.has_response() || world_session.has_response();
						}

						// No value means that the session has not received a valid first handshake.
						const std::optional<KShared::Core::Id::BaseIdType> &get_client_id() const {
							return system_session.get_client_id();
						}

						Response pop_response() {
							if (system_session.has_response()) {
								return system_session.pop_response().value();
							}
							if (world_session.has_response()) {
								return world_session.pop_response().value();
							}
							throw std::runtime_error("SessionManager response queue is empty");
						}
				};


			} // namespace Connection
		} // namespace ServerSide
	} // namespace Networking
} // namespace Karkinolution
