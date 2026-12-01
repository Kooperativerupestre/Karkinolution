#pragma once

#include "karkinolution/networking/client_side/client/alias.hpp"
#include "karkinolution/networking/client_side/client/client.hpp"
#include "karkinolution/networking/frame/system/motor.hpp"
#include "karkinolution/networking/frame/system/parser/parser.hpp"
#include "karkinolution/networking/scope/motor.hpp"

#include <array>
#include <asio/read.hpp>
#include <asio/write.hpp>
#include <exception>
#include <gtest/gtest.h>
#include <karkinolution/networking/asio_types.hpp>
#include <span>
#include <thread>

namespace Karkinolution::Testing::Networking {

	using Karkinolution::Networking::Acceptor;
	using Karkinolution::Networking::EndPoint;
	using Karkinolution::Networking::IoContext;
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
				std::thread        server_thread{[this, &server_error] {
                    try {
                        accept_peer();
                        std::array<std::byte, 15> request{};
                        asio::read(*peer_, asio::buffer(request));

                        const auto frame = std::span<const std::byte>{request.data() + 1, request.size() - 1};
                        const auto call =
                            Karkinolution::Networking::Frames::System::Parser::parse_system_call_frame(frame);
                        first_request_was_handshake_ = request.front() == std::byte{0}
                            && call.get_sub_type()
                                == Karkinolution::Networking::Frames::System::SystemCallSubTypes::HANDSHAKE
                            && call.get_payload().empty();

                        const auto response = Karkinolution::Networking::Scope::Motor::make_system_frame(
                            Karkinolution::Networking::Frames::System::Motor::make_raw_system_output(
                                Karkinolution::Networking::Frames::System::SystemOutputSubTypes::None,
                                call.get_id(),
                                std::vector<std::byte>{}));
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

		private:

			IoContext             io_;
			Acceptor              acceptor_;
			std::optional<Socket> peer_;
			bool                  first_request_was_handshake_ = false;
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
