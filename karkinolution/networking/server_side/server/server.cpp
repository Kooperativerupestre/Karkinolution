#include "karkinolution/networking/server_side/server/server.hpp"

#include "karkinolution/global_aliasses.hpp"
#include "karkinolution/logger.hpp"
#include "karkinolution/networking/port.hpp"
#include "karkinolution/networking/server_side/connection/connection.hpp"
#include "karkinolution/networking/server_side/connection/simulation_adapter/simulation_adapter.hpp"
#include "karkinolution/world/world_storage.hpp"
#include "shared/core/id.hpp"

#include <algorithm>
#include <asio/strand.hpp>
#include <asio/write.hpp>
#include <csignal>
#include <format>
#include <iomanip>
#include <iostream>
#include <span>
#include <utility>

namespace Karkinolution::Networking::ServerSide::Server {
	void Server::stop() {
		logger.log<LogLevel::Info>("Stopping server...");

		// This server intentionally does not call io_context.stop() explicitly: doing so would require tracking each
		// connection's lifetime, which would likely add considerable complexity. Instead, it relies on
		// io_context::run() returning naturally once all handlers have completed and no work remains.
		// Previously, closing the acceptor and canceling the signal wait before stopping connections let run() return
		// before Connection::close() posted its finish handlers. Those handlers never ran, and WorldStorage destruction
		// reported "Tried to delete an UniqueGift while it was taken". Stop connections first so their finish handlers
		// are queued while the accept and signal operations still keep run() active; then cancel those operations.
		connections.stop();
		logger.log<LogLevel::Debug>("Closed the ConnectionsManager");
		acceptor_.close();
		logger.log<LogLevel::Debug>("Closed the acceptor of the server...");
		signals_.cancel();
	}

	Server::Server(IoContext &io_context, Port port, Karkinolution::World::WorldStorage &world)
		: world_storage_(world)
		, simulation_(world_storage_)
		, io_context(io_context)
		, acceptor_(io_context)
		, signals_(io_context, SIGINT, SIGTERM) {
		logger.log<LogLevel::Info>("Karkinolution server is initializing 🦀");
		logger.log<LogLevel::Info>(std::format("Port: {}", port));

		logger.log<LogLevel::Debug>("Opening protocol tcp v4");
		acceptor_.open(asio::ip::tcp::v4());

		const auto reuse_address = true;

		if (reuse_address) {
			logger.log<LogLevel::Info>("Reuse address: true");
		} else {
			logger.log<LogLevel::Info>("Reuse address: false");
		}
		acceptor_.set_option(asio::socket_base::reuse_address(true));


		logger.log<LogLevel::Debug>("Binding acceptor...");
		acceptor_.bind(asio::ip::tcp::endpoint(asio::ip::tcp::v4(), port));

		logger.log<LogLevel::Debug>("Listening...");
		acceptor_.listen();
		signals_.async_wait([this](const AsioErrorCode &error, int signal) {
			if (error) {
				return;
			}

			logger.log<LogLevel::Info>(std::format("\nReceived signal {}.", signal));

			stop();
		});

		accept();
	}

	void Server::accept() {
		acceptor_.async_accept(asio::make_strand(io_context), [this](const AsioErrorCode &error, Socket socket) {
			if (error) {
				return;
			}

			logger.log<LogLevel::Info>("Accepted new connection");

			auto connection_id = next_connection_id.fetch_add(1);

			auto connection_preset = Connection::ConnectionPreset{std::move(socket), connection_id, simulation_};


			logger.log<LogLevel::Info>(std::format("Connection created with id = {}", connection_id));

			connections.add(std::move(connection_preset));

			accept();
		});
	}

	Server::~Server() {
		logger.log<LogLevel::Info>("Server was killed🦀");
	}
} // namespace Karkinolution::Networking::ServerSide::Server
