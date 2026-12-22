// Routine request and response messages use Trace because normal application flows can emit them hundreds of times,
// flooding logs with information that is usually unnecessary; Trace keeps them available for detailed logging.
#include "karkinolution/networking/client_side/client/client.hpp"

#include "karkinolution/logger.hpp"
#include "karkinolution/networking/client_side/client/alias.hpp"
#include "karkinolution/networking/client_side/client/pending_request.hpp"
#include "karkinolution/networking/client_side/client/protocol/events_queue.hpp"
#include "karkinolution/networking/client_side/client/protocol_session.hpp"
#include "karkinolution/networking/client_side/error.hpp"
#include "karkinolution/networking/frame/system/contract.hpp"
#include "karkinolution/networking/frame/system/message_interpreters/system.hpp"

#include <asio/bind_executor.hpp>
#include <asio/connect.hpp>
#include <asio/post.hpp>
#include <asio/write.hpp>
#include <cassert>
#include <chrono>
#include <exception>
#include <format>
#include <future>
#include <karkinolution/networking/asio_types.hpp>
#include <karkinolution/networking/frame/system/motor.hpp>
#include <karkinolution/networking/frame/world/motor.hpp>
#include <karkinolution/networking/scope/motor.hpp>
#include <memory>
#include <shared/functional/scope_guard.hpp>
#include <thread>

namespace Karkinolution::Networking::ClientSide {

	void SendingState::reset() {
		raw_frame_.reset();
		is_sending_ = false;
		scope_.reset();
		has_finished_.reset();
	}

	SendingState::operator bool() const noexcept {
		return is_sending_;
	}

	bool SendingState::reset_if_finished() {
		if (!has_finished_.value_or(false)) {
			return false;
		}
		reset();
		return true;
	}

	asio::const_buffer SendingState::take_buffer() const {
		if (has_finished_.value_or(false) && raw_frame_) {
			return asio::buffer(*raw_frame_);
		}
		return asio::const_buffer{};
	}

	bool SendingState::prepare_sending_state(Scope::Scope scope) {
		if (is_prepared()) {
			return false;
		}
		scope_ = scope;

		is_sending_   = true;
		has_finished_ = false;
		raw_frame_.emplace();
		return true;
	}

	bool SendingState::enqueue_raw_bytes(std::span<const std::byte> new_bytes) {
		if (has_finished_.value_or(false) || !is_sending()) {
			return false;
		}
		assert(raw_frame_);

		for (size_t i = 0; i < new_bytes.size(); i++) {
			raw_frame_->push_back(new_bytes[i]);
		}
		return true;
	}

	bool SendingState::mark_as_finished() {
		if (!is_sending_) {
			return false;
		}
		has_finished_ = true;
		return true;
	}

	namespace Client {

		Client::Client(Karkinolution::Networking::IoContext &io, Config config, const std::string &name)
			: name(name)
			, config(std::move(config))
			, io_context_(io)
			, strand_(asio::make_strand(io_context_))
			, socket_(io_context_) {
			id = client_count.fetch_add(1);
		}

		Client::~Client() {
			stop_new_async_operations();
			wait_until_zero_async_operations();
		}

		void Client::on_error(const std::string &error_message) {
			logger.log<LogLevel::Error>(
				std::format("Client {} encountered an error: {}", get_nickname(), error_message));
			disconnect();
		}

		void Client::on_closed() {
			disconnect();
		}

		void Client::reset() {
			sending_state.reset();
			session.reset();
			connection_id.reset();
		}

		void Client::disconnect() {
			asio::post(strand_, [this] {
				asio::error_code ec;
				socket_.shutdown(asio::ip::tcp::socket::shutdown_both, ec);
				socket_.close(ec);
				if (connected.exchange(false)) {
					connection_id.reset();
					logger.log<LogLevel::Info>(std::format("Client {} disconnected", get_nickname()));
				}
				reset();
			});
		}

		void Client::connect() {
			if (connected) {
				logger.log<LogLevel::Warning>(
					std::format("Client {} cannot connect because it is already connected", get_nickname()));
				throw ClientError("Client is already connected");
			}

			logger.log<LogLevel::Debug>(
				std::format("Client {} resolving {}:{}", get_nickname(), config.host, config.port));
			Karkinolution::Networking::AsioResolver  resolver(io_context_);
			Karkinolution::Networking::AsioErrorCode error;

			const auto endpoints = resolver.resolve(config.host, std::to_string(config.port), error);

			if (error) {
				const auto message =
					std::format("Failed to resolve {}:{}: {}", config.host, config.port, error.message());
				logger.log<LogLevel::Error>(std::format("Client {}: {}", get_nickname(), message));
				throw ClientError(message);
			}

			error.clear();

			asio::connect(socket_, endpoints, error);

			if (error) {
				const auto message =
					std::format("Failed to connect to {}:{}: {}", config.host, config.port, error.message());
				logger.log<LogLevel::Error>(std::format("Client {}: {}", get_nickname(), message));
				throw ClientError(message);
			}
			connected = true;
			stopped_new_async_operations.store(false);
			logger.log<LogLevel::Info>(
				std::format("Client {} connected to {}:{}", get_nickname(), config.host, config.port));
			asio::post(strand_, [this] {
				receive();
			});

			const auto handshake_response = handshake_and_await();
			if (!handshake_response || !handshake_response.value().has_value()) {
				logger.log<LogLevel::Error>(
					std::format("Client {} failed to complete the initial handshake", get_nickname()));
				disconnect();
				stop_new_async_operations();
				wait_until_zero_async_operations();
				throw ClientError("Failed to complete the initial system handshake");
			}
		}

		RequestId Client::send_without_waiting_world_scope(const WorldRequestData &data) {
			Validator::validate_is_connected(*this);

			const auto request_id = next_request_id.fetch_add(1);
			auto       raw_frame  = Karkinolution::Networking::Scope::Motor::make_world_frame(
                Karkinolution::Networking::Frames::World::Motor::make_request_raw_bytes(data.sub_type,
                                                                                        request_id,
                                                                                        data.resource,
                                                                                        data.payload,
                                                                                        data.extra));

			session.register_world_request(request_id);
			logger.log<LogLevel::Trace>(std::format("Client {} queued world request {}", get_nickname(), request_id));
			asio::post(strand_, [this, frame = std::move(raw_frame)]() mutable {
				session.enqueue_world_request(frame);
				send();
			});

			return request_id;
		}

		WorldResponseResult Client::request_world_scope(const WorldRequestData &data) {
			Validator::validate_is_connected(*this);

			const auto request_id = send_without_waiting_world_scope(data);
			const auto output     = session.await_world_response(request_id);

			if (!output) {
				if (output.error() == Protocol::RequestFailure::DISCONNECTION) {
					logger.log<LogLevel::Error>(
						std::format("Client {} lost connection while waiting for world request {}",
									get_nickname(),
									request_id));
					throw ClientError("Tried to request with the client disconnected");
				}
				logger.log<LogLevel::Warning>(
					std::format("Client {} timed out waiting for world request {}", get_nickname(), request_id));
				return std::unexpected(Protocol::RequestFailure::CANCEL);
			}
			return output;
		}

		WorldResponseResult Client::pop_response_world_scope(Frames::World::RequestId id) {
			const auto output = session.pop_world_response(id);

			if (!output) {
				if (output.error() == Protocol::RequestFailure::DISCONNECTION) {
					throw ClientError("Tried to pop a response with the client disconnected");
				}
				return std::unexpected(Protocol::RequestFailure::CANCEL);
			}
			return output;
		}

		RequestId Client::send_without_waiting_system_scope(const SystemRequestData &data) {
			Validator::validate_is_connected(*this);

			const auto request_id = next_request_id.fetch_add(1);
			const auto raw_Frame  = Scope::Motor::make_system_frame(
                Frames::System::Motor::make_raw_system_call(data.sub_type, request_id, data.payload, data.extra));


			session.register_system_request(request_id);
			logger.log<LogLevel::Trace>(std::format("Client {} queued system request {}", get_nickname(), request_id));

			asio::post(strand_, [this, frame = std::move(raw_Frame)]() mutable {
				session.enqueue_system_request(frame);
				send();
			});
			return request_id;
		}

		RequestId Client::handshake() {
			const auto handshake_payload = Frames::System::MessageInterpreters::Request::SRI::make_handshake(id);
			return send_without_waiting_system_scope(SystemRequestData{
				.sub_type = Frames::System::SystemCallSubTypes::HANDSHAKE,
				.payload  = std::vector<std::byte>(handshake_payload.begin(), handshake_payload.end())});
		}

		SystemResponseResult Client::handshake_and_await() {
			const auto handshake_payload = Frames::System::MessageInterpreters::Request::SRI::make_handshake(id);
			auto       response          = request_system_scope(SystemRequestData{
							   .sub_type = Frames::System::SystemCallSubTypes::HANDSHAKE,
							   .payload  = std::vector<std::byte>(handshake_payload.begin(), handshake_payload.end())});

			if (response && response.value().has_value()
				&& response.value()->get_sub_type() != Frames::System::SystemOutputSubTypes::None) {
				const auto message = "Server returned an unexpected response to the system handshake";
				on_error(message);
				throw ClientError(message);
			}
			if (!response || !response.value().has_value()) {
				return response;
			}

			const auto &handshake_response = response.value().value();
			if (handshake_response.get_payload().size()
				!= Frames::System::MessageInterpreters::Layout::ResponseHandshake::TOTAL_SIZE) {
				const auto message = "Server returned an invalid connection ID in the system handshake";
				on_error(message);
				throw ClientError(message);
			}

			const auto received_connection_id =
				Frames::System::MessageInterpreters::Response::DSI::get_handshake(handshake_response.get_payload());
			if (connection_id && connection_id.value() != received_connection_id) {
				const auto message =
					std::format("Client {} received connection id {} but is already connected to connection id {}",
								get_nickname(),
								received_connection_id,
								connection_id.value());
				logger.log<LogLevel::Error>(message);
				throw ClientError(message);
			}

			connection_id = received_connection_id;
			// Keep this at Debug because tests rely on it to quickly trace which connection the client joined.
			logger.log<LogLevel::Debug>(std::format("Client {} received a handshake response from connection id {}",
													get_nickname(),
													received_connection_id));

			return response;
		}

		SystemResponseResult Client::pop_response_system_scope(RequestId id) {
			const auto output = session.pop_system_response(id);

			if (!output) {
				if (output.error() == Protocol::RequestFailure::DISCONNECTION) {
					throw ClientError("Tried to pop a response with the client disconnected");
				}
				return std::unexpected(Protocol::RequestFailure::CANCEL);
			}
			return output;
		}

		SystemResponseResult Client::request_system_scope(const SystemRequestData &data) {
			Validator::validate_is_connected(*this);
			const auto request_id = send_without_waiting_system_scope(data);
			const auto output     = session.await_system_response(request_id);
			if (!output) {
				if (output.error() == Protocol::RequestFailure::DISCONNECTION) {
					logger.log<LogLevel::Error>(
						std::format("Client {} lost connection while waiting for system call {}",
									get_nickname(),
									request_id));
					throw ClientError("Tried to request with the client disconnected");
				}
				logger.log<LogLevel::Warning>(
					std::format("Client {} timed out waiting for system call {}", get_nickname(), request_id));
				return std::unexpected(Protocol::RequestFailure::CANCEL);
			}
			return output;
		}

		void Client::send() {
			if (!connected || sending_state || stopped_new_async_operations) {
				return;
			}

			auto bytes = session.pop_request_front();

			if (!bytes) {
				return;
			}

			sending_state.prepare_sending_state(bytes.see_scope().value());
			sending_state.enqueue_raw_bytes(bytes.see_frame().value());

			sending_state.mark_as_finished();
			const auto scope_name = bytes.see_scope().value() == Scope::Scope::WORLD ? "world" : "system";
			current_async_operations_running.increment();
			try {
				asio::async_write(
					socket_,
					sending_state.take_buffer(),

					asio::bind_executor(strand_,
										[this, scope_name](const Karkinolution::Networking::AsioErrorCode &error,
														   std::size_t                                     bytes_sent) {
											KShared::Functional::ScopeGuard scope_guard{[this]() noexcept {
												current_async_operations_running.decrement();
											}};
											if (error) {
												if (error == asio::error::operation_aborted) {
													sending_state.reset();
													return;
												}
												on_error(error.message());
												return;
											}
											if (!connected) {
												// `disconnect()` may have already run `reset()` on the strand while
												// this `async_write` was completing, so `sending_state` can already be
												// cleared.
												sending_state.reset();
												return;
											}
											const auto has_reseted = sending_state.reset_if_finished();
											assert(has_reseted);
											logger.log<LogLevel::Trace>(
												std::format("Client {} sent {}-scope frame ({} bytes)",
															get_nickname(),
															scope_name,
															bytes_sent));
											send();
										}));
			} catch (...) {
				current_async_operations_running.decrement();
				logger.log<LogLevel::Error>(
					std::format("Client {} failed to start an asynchronous write", get_nickname()));
				throw;
			}
		}

		void Client::receive() {
			if (stopped_new_async_operations) {
				return;
			}
			current_async_operations_running.increment();
			try {
				socket_.async_read_some(
					asio::buffer(temporary_responses),
					asio::bind_executor(
						strand_,
						[this](const Karkinolution::Networking::AsioErrorCode &error, std::size_t bytes_received) {
							KShared::Functional::ScopeGuard scope_guard{[this]() noexcept {
								current_async_operations_running.decrement();
							}};

							if (error) {
								if (error == asio::error::eof) {
									on_closed();
									return;
								} else if (error == asio::error::operation_aborted) {
									return;
								}

								on_error(error.message());
								return;
							}
							try {
								session.receive(std::span<const std::byte>{temporary_responses.data(), bytes_received});
							} catch (const std::exception &e) {
								on_error(e.what());
								return;
							}

							receive();
						}));
			} catch (...) {
				current_async_operations_running.decrement();
				logger.log<LogLevel::Error>(
					std::format("Client {} failed to start an asynchronous read", get_nickname()));
				throw;
			}
		}

		bool Client::has_event_receiver() const {
			return session.has_event_receiver();
		}

		Protocol::EventReceiver Client::take_event_receiver() {
			return session.take_event_receiver();
		}

		void Client::stop_new_async_operations() {
			if (io_context_.stopped()) {
				// The io_context has no running executor (e.g. during RuntimeClient teardown after runner.join()),
				// so posting to the strand would never execute and future.get() would deadlock.
				stopped_new_async_operations.store(true);
				asio::error_code ec;
				socket_.cancel(ec);
				return;
			}

			auto promise = std::make_shared<std::promise<void>>();
			auto future  = promise->get_future();

			asio::post(strand_, [this, promise] {
				stopped_new_async_operations.store(true);
				asio::error_code ec;
				socket_.cancel(ec);
				promise->set_value();
			});
			future.get();
		}

		// RuntimeClient

		RuntimeClient::RuntimeClient(Config config, std::string name)
			: io()
			, guard(io.get_executor())
			, config(std::move(config))
			, name(std::move(name))
			, client(io, this->config, this->name)
			, runner([this] {
				io.run();
			}) {}

		RuntimeClient::~RuntimeClient() noexcept {
			disconnect();
			guard.reset();
			if (runner.joinable()) {
				runner.join();
			}
		}

		bool RuntimeClient::is_connected() const noexcept {
			return client.is_connected();
		}

		bool RuntimeClient::connect() noexcept {
			try {
				if (is_connected()) {
					return true;
				}
				client.connect();
				return client.is_connected();
			} catch (const std::exception &exception) {
				if (client.is_connected()) {
					client.disconnect();
				}
				client.stop_new_async_operations();
				client.wait_until_zero_async_operations();
				logger.log<LogLevel::Error>(
					std::format("RuntimeClient {} failed to connect: {}", name, exception.what()));
				return false;
			} catch (...) {
				if (client.is_connected()) {
					client.disconnect();
				}
				client.stop_new_async_operations();
				client.wait_until_zero_async_operations();
				logger.log<LogLevel::Error>(std::format("RuntimeClient {} failed to connect: unknown exception", name));
				return false;
			}
		}

		bool RuntimeClient::has_event_receiver() const {
			return client.has_event_receiver();
		}

		Protocol::EventReceiver RuntimeClient::take_world_receiver() {
			return client.take_event_receiver();
		}

		bool RuntimeClient::disconnect() noexcept {
			try {
				if (client.is_connected()) {
					client.disconnect();
				}
				client.stop_new_async_operations();
				client.wait_until_zero_async_operations();
				return true;
			} catch (const std::exception &exception) {
				logger.log<LogLevel::Error>(
					std::format("RuntimeClient {} failed to disconnect cleanly: {}", name, exception.what()));
				return false;
			} catch (...) {
				logger.log<LogLevel::Error>(
					std::format("RuntimeClient {} failed to disconnect cleanly: unknown exception", name));
				return false;
			}
		}

		SystemResponseResult RuntimeClient::pop_response_system_scope(RequestId id) {
			Validator::validate_is_connected(*this);

			return client.pop_response_system_scope(id);
		}

		SystemResponseResult RuntimeClient::request_system_scope(const SystemRequestData &data) {
			Validator::validate_is_connected(*this);

			return client.request_system_scope(data);
		}

		RequestId RuntimeClient::handshake() {
			Validator::validate_is_connected(*this);

			return client.handshake();
		}

		SystemResponseResult RuntimeClient::handshake_and_await() {
			Validator::validate_is_connected(*this);

			return client.handshake_and_await();
		}

		RequestId RuntimeClient::send_without_waiting_system_scope(const SystemRequestData &data) {
			Validator::validate_is_connected(*this);

			return client.send_without_waiting_system_scope(data);
		}

		WorldResponseResult RuntimeClient::pop_response_world_scope(Frames::World::RequestId id) {
			Validator::validate_is_connected(*this);
			return client.pop_response_world_scope(id);
		}

		WorldResponseResult RuntimeClient::request_world_scope(const WorldRequestData &data) {
			Validator::validate_is_connected(*this);
			return client.request_world_scope(data);
		}

		Frames::World::RequestId RuntimeClient::send_without_waiting_world_scope(const WorldRequestData &data) {
			Validator::validate_is_connected(*this);
			return client.send_without_waiting_world_scope(data);
		}

	} // namespace Client
} // namespace Karkinolution::Networking::ClientSide
