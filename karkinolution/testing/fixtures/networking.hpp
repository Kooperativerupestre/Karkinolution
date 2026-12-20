#pragma once

#include "karkinolution/networking/client_side/client/alias.hpp"
#include "karkinolution/networking/client_side/client/client.hpp"
#include "karkinolution/networking/frame/system/message_interpreters/system.hpp"
#include "karkinolution/networking/frame/system/motor.hpp"
#include "karkinolution/networking/frame/system/parser/parser.hpp"
#include "karkinolution/networking/scope/motor.hpp"

#include <array>
#include <asio/io_context.hpp>
#include <asio/read.hpp>
#include <asio/write.hpp>
#include <chrono>
#include <cstddef>
#include <exception>
#include <functional>
#include <gtest/gtest.h>
#include <karkinolution/networking/asio_types.hpp>
#include <span>
#include <thread>
#include <vector>

namespace Karkinolution::Testing::Networking {

	using Karkinolution::Networking::Acceptor;
	using Karkinolution::Networking::AsioErrorCode;
	using Karkinolution::Networking::EndPoint;
	using Karkinolution::Networking::IoContext;
	using Karkinolution::Networking::Port;
	using Karkinolution::Networking::Socket;

	class FakeServer {
		public:

			FakeServer()
				: acceptor_(io_, EndPoint(asio::ip::address_v4::loopback(), 0)) {}

			std::uint16_t port() const {
				return acceptor_.local_endpoint().port();
			}

			void accept_peer() {
				peer_.emplace(io_);
				acceptor_.accept(*peer_);
			}

			template <typename ClientType> void connect_client(ClientType &client) {
				std::exception_ptr server_error;
				std::thread        server_thread{[this, &client, &server_error] {
                    try {
                        accept_peer();
                        std::array<std::byte, 23> request{};
                        asio::read(*peer_, asio::buffer(request));

                        const auto frame = std::span<const std::byte>{request.data() + 1, request.size() - 1};
                        const auto call =
                            Karkinolution::Networking::Frames::System::Parser::parse_system_call_frame(frame);
                        first_request_was_handshake_ = request.front() == std::byte{0}
                            && call.get_sub_type()
                                == Karkinolution::Networking::Frames::System::SystemCallSubTypes::HANDSHAKE
                            && Karkinolution::Networking::Frames::System::MessageInterpreters::Request::DSI::
                                    get_handshake(call.get_payload())
                                == client.get_id();

                        const auto response = Karkinolution::Networking::Scope::Motor::make_system_frame(
                            Karkinolution::Networking::Frames::System::Motor::make_raw_response(
                                Karkinolution::Networking::Frames::System::SystemOutputSubTypes::None,
                                call.get_id(),
                                Karkinolution::Networking::Frames::System::MessageInterpreters::Response::SRI::
                                    make_handshake(17)));
                        send_bytes(response);
                    } catch (...) {
                        server_error = std::current_exception();
                    }
                }};

				try {
					client.connect();
				} catch (...) {
					server_thread.join();
					if (server_error) {
						std::rethrow_exception(server_error);
					}
					throw;
				}

				server_thread.join();
				if (server_error) {
					std::rethrow_exception(server_error);
				}
			}

			bool first_request_was_handshake() const {
				return first_request_was_handshake_;
			}

			void drop_conection() {
				peer_->close();
			}

			void send_bytes(std::span<const std::byte> bytes) {
				asio::write(*peer_, asio::buffer(bytes.data(), bytes.size()));
			}

			void respond_to_handshake(Karkinolution::Networking::ConnectionId connection_id) {
				std::array<std::byte, 23> request{};
				asio::read(*peer_, asio::buffer(request));
				const auto call = Karkinolution::Networking::Frames::System::Parser::parse_system_call_frame(
					std::span<const std::byte>{request.data() + 1, request.size() - 1});
				const auto response = Karkinolution::Networking::Scope::Motor::make_system_frame(
					Karkinolution::Networking::Frames::System::Motor::make_raw_response(
						Karkinolution::Networking::Frames::System::SystemOutputSubTypes::None,
						call.get_id(),
						Karkinolution::Networking::Frames::System::MessageInterpreters::Response::SRI::make_handshake(
							connection_id)));
				send_bytes(response);
			}

		private:

			IoContext             io_;
			Acceptor              acceptor_;
			std::optional<Socket> peer_;
			bool                  first_request_was_handshake_ = false;
	};

	/// Blocking raw TCP client for tests that talk to a real server and need full control over the bytes sent,
	/// including invalid ones. It does not use the real Client, so it never validates or rewrites what is sent.
	class RawClient {
		public:

			/// A scope byte that is not a valid Scope, so the server must reject it while routing a frame.
			static constexpr std::byte INVALID_SCOPE_BYTE{0xff};

			/// Connects (blocking) to 127.0.0.1:port. Throws on failure.
			explicit RawClient(Port port)
				: socket_(io_) {
				socket_.connect(EndPoint(asio::ip::address_v4::loopback(), port));
			}

			/// Several complete system handshake frames, back to back, ready to be sent in one write.
			/// Call ids are first_id, first_id + 1, ...
			static std::vector<std::byte>
			make_handshake_burst(std::size_t                                        count,
								 Karkinolution::Networking::Frames::Base::RequestId first_id  = 1,
								 KShared::Core::Id::BaseIdType                      client_id = 1) {
				std::vector<std::byte> bytes;
				for (std::size_t index = 0; index < count; ++index) {
					const auto frame = Karkinolution::Networking::Scope::Motor::make_system_frame(
						Karkinolution::Networking::Frames::System::Motor::make_raw_system_call(
							Karkinolution::Networking::Frames::System::SystemCallSubTypes::HANDSHAKE,
							first_id + static_cast<Karkinolution::Networking::Frames::Base::RequestId>(index),
							Karkinolution::Networking::Frames::System::MessageInterpreters::Request::SRI::
								make_handshake(client_id)));
					bytes.insert(bytes.end(), frame.begin(), frame.end());
				}
				return bytes;
			}

			/// Sends all bytes in a single write.
			void send_bytes(std::span<const std::byte> bytes) {
				asio::write(socket_, asio::buffer(bytes.data(), bytes.size()));
			}

			/// Reads exactly `out.size()` bytes (blocking) from the socket.
			void read_exact(std::span<std::byte> out) {
				asio::read(socket_, asio::buffer(out.data(), out.size()));
			}

			/// Reads and discards everything the server sends until it closes the connection (EOF or error).
			/// Returns false if that does not happen within the timeout.
			bool wait_until_closed_by_peer(std::chrono::milliseconds timeout) {
				std::array<std::byte, 4096> sink{};
				bool                        closed = false;
				std::function<void()>       read_more;

				read_more = [&] {
					socket_.async_read_some(asio::buffer(sink), [&](const AsioErrorCode &error, std::size_t) {
						if (error) {
							closed = true;
							return;
						}
						read_more();
					});
				};

				io_.restart();
				read_more();
				io_.run_for(timeout);

				const bool result = closed;

				// The pending read still refers to this function's locals, so it must finish before they die.
				socket_.cancel();
				io_.restart();
				io_.run();

				return result;
			}

		private:

			IoContext io_;
			Socket    socket_;
	};

	class ClientTest : public ::testing::Test {
		protected:

			FakeServer server;

			asio::io_context                                           io;
			asio::executor_work_guard<asio::io_context::executor_type> guard{io.get_executor()};
			std::thread                                                runner{[this] {
                io.run();
            }};

			~ClientTest() override {
				guard.reset();
				runner.join();
			}
	};

} // namespace Karkinolution::Testing::Networking
