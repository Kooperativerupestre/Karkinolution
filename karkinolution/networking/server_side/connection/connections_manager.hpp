#pragma once

#include "karkinolution/logger.hpp"
#include "karkinolution/networking/connection_id.hpp"
#include "shared/core/error.hpp"

#include <format>
#include <karkinolution/networking/server_side/connection/connection.hpp>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <utility>

namespace Karkinolution {
	namespace Networking::ServerSide::Connection {
		class ConnectionsManager {
			private:

				using Map = std::unordered_map<ConnectionId, std::shared_ptr<Connection>>;

				Map                connections;
				mutable std::mutex mutex;
				bool               stopped = false;

			public:

				ConnectionsManager() {}

				void remove(ConnectionId id) {
					std::shared_ptr<Connection> doomed;

					{
						std::lock_guard lock{mutex};
						auto            it = connections.find(id);

						if (it == connections.end()) {
							logger.log<LogLevel::Info>(
								std::format("ConnectionsManager::remove could not find connection ID {}", id));
							return;
						}

						doomed = std::move(it->second);
						connections.erase(it);
						logger.log<LogLevel::Info>(
							std::format("ConnectionsManager::remove found and removed connection ID {}", id));
					}
					logger.log<LogLevel::Trace>(
						std::format("ConnectionsManager::remove released manager ownership for connection ID {}", id));
				}

				void add(ConnectionPreset &&preset) {
					auto connection = std::make_shared<Connection>(std::move(preset.socket),
																   preset.simulation,
																   preset.id,
																   [this](ConnectionId id) {
																	   remove(id);
																   });
					{
						std::lock_guard lock{mutex};
						if (stopped) {
							return;
						}

						if (connections.contains(preset.id)) {
							throw KShared::Errors::SimulationError{"duplicate connection id"};
						}

						connections.emplace(preset.id, connection);
					}
					connection->start();
				}

				void stop() {
					Map snapshot;
					{
						std::lock_guard lock{mutex};
						stopped = true;
						snapshot.swap(connections);
					}
					for (auto &[_, c] : snapshot) {
						c->close(); // Posts the close request without waiting.
					}
				}
		};
	} // namespace Networking::ServerSide::Connection
} // namespace Karkinolution