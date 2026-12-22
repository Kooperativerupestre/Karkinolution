#pragma once

#include "karkinolution/logger.hpp"
#include "karkinolution/networking/client_side/client/client.hpp"
#include "karkinolution/networking/client_side/error.hpp"
#include "karkinolution/networking/client_side/interpreters/concepts.hpp"
#include "karkinolution/networking/client_side/interpreters/system.hpp"
#include "karkinolution/networking/client_side/world/world.hpp"
#include "karkinolution/networking/client_side/world/worlds_storage.hpp"
#include "karkinolution/world/id.hpp"
#include "karkinolution/world/preset.hpp"
#include "shared/ownership/unique_gift.hpp"

#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace Karkinolution {
	namespace Networking {
		namespace ClientSide {
			template <AsClient T> class SynchronizedEnvironment {
				private:

					// The unique_ptr allows clients without move operations to be transferred
					// to this class, giving it ownership of the client.
					std::unique_ptr<T> client_;

					World::WorldsStorageSynchronizer<T> worlds_storage;

					void must_be_connected(std::string &&message) const {
						if (!client_->is_connected()) {
							logger.log<LogLevel::Error>(message);
							throw ClientError(message);
						}
					}

				public:

					SynchronizedEnvironment(std::unique_ptr<T> client)
						: client_(std::move(client))
						, worlds_storage(*client_) {}

					void connect() {
						client_->connect();
					}

					void disconnect() {
						client_->disconnect();
					}

					bool is_connected() const {
						return client_->is_connected();
					}

					Client::WorldResponseResult request_world_scope(const Client::WorldRequestData &data) {
						must_be_connected("The SynchronizedClient should be connected to request something");
						return client_->request_world_scope(data);
					}

					bool has_current_world() const {
						return worlds_storage.has_current_world();
					}

					bool set_current_world(World::WorldId id) {
						must_be_connected("The SynchronizedClient should be connected to set a current world");
						return worlds_storage.set_current_world(id) == World::SetWorldOutput::EXISTS_AND_COULD;
					}

					std::optional<World::WorldId> create_world(const World::WorldPreset &preset, bool auto_connect) {
						must_be_connected("The SynchronizedClient should be connected to create a world");

						return worlds_storage.create_world(preset, auto_connect);
					}

					bool unset_current_world() {
						return worlds_storage.clear_current_world() == World::ClearCurrentWorldIdOutput::CLEANED;
					}

					std::optional<KShared::Ownership::GiftLease<const ClientSide::World::World>>
					take_current_world() const {
						return worlds_storage.see_current_world();
					}

					std::optional<KShared::Ownership::GiftLease<ClientSide::World::World>> take_current_world() {
						return worlds_storage.see_current_world();
					}

					void sync_after_client_connects() {
						worlds_storage.sync_after_client_connects();
					}

					Protocol::EventReceiver take_world_receiver()
						requires requires(T &client) { client.take_world_receiver(); }
					{
						return client_->take_world_receiver();
					}
			};


		} // namespace ClientSide
	} // namespace Networking
} // namespace Karkinolution