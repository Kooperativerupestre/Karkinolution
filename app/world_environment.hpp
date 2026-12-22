#pragma once

#include "app/errors.hpp"
#include "app/logger.hpp"
#include "app/world_types.hpp"
#include "karkinolution/networking/client_side/client/client.hpp"
#include "karkinolution/networking/client_side/client/protocol/events_queue.hpp"
#include "karkinolution/world/world.hpp"
#include "shared/math/units.hpp"

#include <app/aliases.hpp>
#include <app/commanders/concepts.hpp>
#include <cassert>
#include <chrono>
#include <cstddef>
#include <memory>
#include <optional>
#include <shared/ownership/unique_gift.hpp>
#include <utility>
#include <vector>

namespace KApp {
	class WorldEnvironment {
		private:

			SynchronizedEnvironment<Karkinolution::Networking::ClientSide::Client::RuntimeClient> environment;
			Karkinolution::Networking::ClientSide::Protocol::EventReceiver                        event_receiver;

		public:

			WorldEnvironment()
				: environment(std::make_unique<Karkinolution::Networking::ClientSide::Client::RuntimeClient>(
					  Karkinolution::Networking::ClientSide::Client::Config{},
					  "KApp client"))
				, event_receiver(environment.take_world_receiver()) {

				environment.connect();
				const auto has_created =
					environment
						.create_world(Karkinolution::World::WorldPreset{.seed    = 2,
																		.size    = KShared::Math::Units::Size{100, 100},
																		.epsilon = 10},
									  true)
						.has_value();


				if (has_created) {
					app_logger.log<LogLevel::Debug>("The world of app has been created");
				} else {
					app_logger.log<LogLevel::Debug>("The world of app has not been created");
				}
				assert(environment.has_current_world());
				environment.sync_after_client_connects();
			}

			void connect();

			void disconnect();

			bool is_connected() const;

			bool has_current_world() const;

			void throw_if_no_connected(std::string &&message) {
				if (!is_connected()) {
					throw AppError(message);
				}
			}

			std::optional<KShared::Ownership::GiftLease<const World>> take_current_world() const;
			std::optional<KShared::Ownership::GiftLease<World>>       take_current_world();

			WorldResponseResult request_world_scope(const WorldRequestData &data);

			std::vector<Event> pop_n_for(std::size_t n, std::chrono::milliseconds timeout);
	};

	static_assert(Commanders::CanHandleConnectionsAndRequestWorld<WorldEnvironment>);


} // namespace KApp
