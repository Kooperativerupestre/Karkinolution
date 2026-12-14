// Routine request and response messages use Trace because normal application flows can emit them hundreds of times,
// flooding logs with information that is usually unnecessary; Trace keeps them available for detailed logging.
#include "karkinolution/networking/server_side/connection/connection.hpp"

#include "karkinolution/global_aliasses.hpp"
#include "karkinolution/logger.hpp"
#include "karkinolution/networking/connection_id.hpp"
#include "karkinolution/world/world.hpp"
#include "shared/core/id.hpp"

#include <asio/buffer.hpp>
#include <asio/error.hpp>
#include <asio/post.hpp>
#include <asio/write.hpp>
#include <format>
#include <iostream>
#include <karkinolution/networking/frame/system/motor.hpp>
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

				send_next();

				receive();
			});
	}

	void Connection::send_next() {
		if (sending_state.is_sending) {
			return;
		}

		if (!protocol_session.has_response()) {
			return;
		}

		auto response = protocol_session.pop_response();

		sending_state.is_sending = true;

		sending_state.bytes = std::visit(
			[](const auto &response) {
				using Response = std::decay_t<decltype(response)>;
				if constexpr (std::is_same_v<Response, Frames::System::Models::Response::Response>) {
					return Scope::Motor::make_system_frame(
						Frames::System::Motor::make_raw_system_output(response.get_sub_type(),
																	  response.get_call_id(),
																	  response.get_payload()));
				} else {
					return Scope::Motor::make_world_frame(
						Frames::World::Motor::make_raw_response(response.get_cardinality(),
																response.get_sub_type(),
																response.get_request_id(),
																response.get_payload()));
				}
			},
			response);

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
