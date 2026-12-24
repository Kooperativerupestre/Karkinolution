// Routine request and response messages use Trace because normal application flows can emit them hundreds of times,
// flooding logs with information that is usually unnecessary; Trace keeps them available for detailed logging.
#include "karkinolution/networking/server_side/connection/connection.hpp"

#include "karkinolution/global_aliasses.hpp"
#include "karkinolution/logger.hpp"
#include "karkinolution/networking/connection_id.hpp"
#include "karkinolution/networking/frame/system/models.hpp"
#include "karkinolution/networking/frame/world/models.hpp"
#include "karkinolution/world/world.hpp"
#include "shared/core/id.hpp"
#include "shared/functional/unreachable_or_throw.hpp"

#include <asio/buffer.hpp>
#include <asio/error.hpp>
#include <asio/post.hpp>
#include <asio/write.hpp>
#include <format>
#include <iostream>
#include <karkinolution/networking/frame/system/motor.hpp>
#include <karkinolution/networking/frame/world/contract.hpp>
#include <karkinolution/networking/frame/world/interpreters/event.hpp>
#include <karkinolution/networking/frame/world/motor.hpp>
#include <karkinolution/networking/scope/motor.hpp>
#include <system_error>
#include <utility>
#include <variant>

namespace Karkinolution::Networking::ServerSide::Connection {
	void Connection::on_error(const std::string &error_message) {
		logger.log<LogLevel::Error>(std::format("Connection {} failed: {}", id, error_message));


		close();
	}

	void Connection::clear_sending_state() {
		sending_state.bytes.clear();
		sending_state.is_sending = false;
	}

	void Connection::start() {
		logger.log<LogLevel::Info>(std::format("Connection {} started", id));
		receive();
	}

	void Connection::finish() {
		logger.log<LogLevel::Debug>(std::format("Connection {} is closing...", id));
		std::error_code ec;
		socket_.close(ec);
		on_finished_(id);
	}

	void Connection::on_world_event() {
		if (wake_peding_.exchange(true)) {
			return; // Already awake/scheduled; no need to schedule again.
		}

		asio::post(socket_.get_executor(), [self = shared_from_this()] {
			self->wake_peding_ = false; // Clear the flag before draining so concurrent pushes during draining can still
										// schedule a wake-up.
			self->drain_world_events(); // Drain all queued world events.
			self->send_next();          // Send everything at the end.
		});
	}

	void Connection::drain_world_events() {
		if (!world_.world) {
			logger.log<LogLevel::Warning>("Connection was asked to drain world events, but it no longer has a world "
										  "attached");
			return;
		}

		while (auto event = world_.world->get().pop_event()) {
			pending_events.push_back(event.value());
		}
	}

	void Connection::sync_world_subscription() {
		const auto generation_id = world_.generation_id;
		if (seen_world_generation_ == generation_id) {
			return;
		}

		// A generation identifies one attachment, including reconnects to the same world. Clear queued events only
		// after leaving a previously observed attachment; an initial connection has nothing stale to clear.
		if (seen_world_generation_) {
			pending_events.clear();
		}

		// nullopt means disconnected. Store it too, so reconnecting to the same world gets a fresh subscription.
		seen_world_generation_ = generation_id;
		if (!generation_id || !world_.world) {
			return;
		}

		// Capturing `this` could outlive the connection; capturing `shared_from_this()` would keep it alive as long as
		// the world retains this callback. A weak pointer avoids both problems, and the generation check rejects stale
		// callbacks after a detach or a later attachment.
		world_.world->get().on_event_push_do([weak = weak_from_this(), generation_id] {
			if (auto self = weak.lock(); self && self->seen_world_generation_ == generation_id) {
				self->on_world_event();
			}
		});
	}

	Connection::Connection(Socket                  socket,
						   Simulation::Simulation &simulation,
						   ConnectionId            id,
						   FinishedCallback      &&on_finished_callback)
		: id(id)
		, simulation_adapter(simulation, id)
		, protocol_session(simulation_adapter, world_)
		, socket_(std::move(socket))
		, on_finished_(std::move(on_finished_callback)) {}

	void Connection::receive() {
		socket_.async_read_some(
			asio::buffer(temporary_requests),

			[this, self = shared_from_this()](const AsioErrorCode &error, std::size_t bytes_received) {
				if (error) {

					if (error == asio::error::eof) {
						logger.log<LogLevel::Info>(std::format("Connection {} closed by peer", id));
						finish();
					} else if (error != asio::error::operation_aborted) {
						on_error(error.message());
					}


					return;
				}

				logger.log<LogLevel::Trace>(std::format("Connection {} received {} bytes", id, bytes_received));
				try {
					protocol_session.receive(std::span(temporary_requests).first(bytes_received));
				} catch (const std::exception &exception) {
					on_error(exception.what());
					return;
				}

				sync_world_subscription();
				if (world_.world) {
					drain_world_events();
				}
				send_next();

				receive();
			});
	}

	void Connection::send_next() {
		if (sending_state.is_sending) {
			return;
		}


		if (!pending_events.empty()) {
			const auto &entry = pending_events.front();
			if (entry.event.kind_is(Karkinolution::World::Events::Kind::DEATH)) {
				sending_state.bytes = Scope::Motor::make_world_frame(
					Frames::World::Motor::make_raw_event(Frames::World::EventSubTypes::DeathEvent,
														 EventSRI::serialize(entry)));
			} else if (entry.event.kind_is(Karkinolution::World::Events::Kind::ATTACK)) {
				sending_state.bytes = Scope::Motor::make_world_frame(
					Frames::World::Motor::make_raw_event(Frames::World::EventSubTypes::AttackEvent,
														 EventSRI::serialize(entry)));
			} else {
				KShared::Functional::unreachable_or_throw();
			}
			pending_events.pop_front();

		} else if (protocol_session.has_response()) {
			auto response = protocol_session.pop_response();

			sending_state.is_sending = true;

			if (std::holds_alternative<Frames::System::Models::Response::Response>(response)) {
				const auto &r       = std::get<Frames::System::Models::Response::Response>(response);
				sending_state.bytes = Scope::Motor::make_system_frame(
					Frames::System::Motor::make_raw_response(r.get_sub_type(), r.get_call_id(), r.get_payload()));
			} else if (std::holds_alternative<Frames::World::Models::Response::Response>(response)) {
				const auto &r = std::get<Frames::World::Models::Response::Response>(response);

				sending_state.bytes =
					Scope::Motor::make_world_frame(Frames::World::Motor::make_raw_response(r.get_cardinality(),
																						   r.get_sub_type(),
																						   r.get_request_id(),
																						   r.get_payload()));
			} else {
				KShared::Functional::unreachable_or_throw();
			}
		} else {
			return;
		}

		sending_state.is_sending = true;


		asio::async_write(socket_,
						  asio::buffer(sending_state.bytes.data(), sending_state.bytes.size()),

						  [this, self = shared_from_this()](const AsioErrorCode &error, std::size_t bytes_sent) {
							  if (error) {
								  on_error(error.message());
								  return;
							  }

							  clear_sending_state();

							  logger.log<LogLevel::Trace>(
								  std::format("Connection {} sent response ({} bytes)", id, bytes_sent));
							  send_next();
						  });
	}

	// May be called from any thread; does not block.
	void Connection::close() {
		asio::post(socket_.get_executor(), [self = shared_from_this()] {
			self->finish();
		});
	}
} // namespace Karkinolution::Networking::ServerSide::Connection
