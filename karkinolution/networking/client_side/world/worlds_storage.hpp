#pragma once

#include "karkinolution/networking/client_side/client/client.hpp"
#include "karkinolution/networking/client_side/error.hpp"
#include "karkinolution/networking/client_side/interpreters/concepts.hpp"
#include "karkinolution/networking/client_side/interpreters/system.hpp"
#include "karkinolution/networking/client_side/world/world.hpp"
#include "shared/core/error.hpp"
#include "shared/functional/data_structures.hpp"
#include "shared/functional/double_optional_output_enum.hpp"
#include "shared/functional/optional_reference.hpp"
#include "shared/functional/unique_gift.hpp"
#include "shared/functional/update_output_enum.hpp"

#include <karkinolution/world/id.hpp>
#include <karkinolution/world/preset.hpp>
#include <mutex>
#include <optional>
#include <unordered_map>
#include <utility>

namespace Karkinolution {
	namespace Networking {
		namespace ClientSide {
			namespace World {

				enum class WorldInexistenceReason : uint8_t {
					NO_EXISTS,
					NO_EMPLACED
				};

				struct MutableStoredWorld {
						KShared::Functional::OptionalReference<World> world;
						std::optional<WorldInexistenceReason>         inexistence_reason;
				};

				struct ImutableStoredWorld {
						KShared::Functional::OptionalReference<const World> world;
						std::optional<WorldInexistenceReason>               inexistence_reason;
				};

				class WorldStorage {
					private:

						std::unordered_map<WorldId, std::optional<World>> worlds;
						mutable std::mutex                                mutex;

						// Checks whether an ID is registered without acquiring the storage mutex.
						bool has_unlocked_(WorldId id) const {
							return worlds.contains(id);
						}

						// Removes a registered ID without acquiring the storage mutex.
						bool remove_unlocked(WorldId id) {
							if (!has_unlocked_(id)) {
								return false;
							}
							worlds.erase(id);
							return true;
						}

						// Adds a world ID only when it is not already registered.
						bool add_unlocked(WorldId id) {
							if (has_unlocked_(id)) {
								return false;
							}
							worlds[id] = std::nullopt;
							return true;
						}

						// Replaces the stored world when its ID is already registered.
						bool emplace_unlocked_(const World &world) {
							if (!has_unlocked_(world.get_id())) {
								return false;
							}
							worlds[world.get_id()] = world;
							return true;
						}

						// Replaces the stored world when its ID is already registered.
						bool emplace_unlocked_(World &&world) {
							if (!has_unlocked_(world.get_id())) {
								return false;
							}
							worlds[world.get_id()] = std::move(world);
							return true;
						}

						// Replaces an already registered world and reports whether the ID was found.
						KShared::Functional::UpdateOutput update_unlocked(const World &world) {
							if (!has_unlocked_(world.get_id())) {
								return KShared::Functional::UpdateOutput::DOES_NOT_EXIST;
							}

							const auto has_emplaced = emplace_unlocked_(world);

							assert(has_emplaced);
							return KShared::Functional::UpdateOutput::UPDATED;
						}

						// Copies all registered IDs without acquiring the storage mutex.
						std::vector<WorldId> see_all_world_ids_unlocked_() const {
							std::vector<WorldId> ids;
							ids.reserve(worlds.size());

							for (const auto &[id, _] : worlds) {
								ids.push_back(id);
							}
							return ids;
						}

					public:


						// Reports whether the given ID is registered.
						bool has(WorldId id) const {
							std::lock_guard lock{mutex};

							return worlds.contains(id);
						}

						// Reports whether an ID is unknown, registered without a world, or emplaced.
						KShared::Functional::DoubleOptional get_state(WorldId id) const {
							std::lock_guard lock{mutex};

							if (!has_unlocked_(id)) {
								return KShared::Functional::DoubleOptional::DOES_NOT_EXIST;
							}

							const auto &world = worlds.at(id);

							if (world.has_value()) {
								return KShared::Functional::DoubleOptional::EXISTS_AND_HAS;
							}
							return KShared::Functional::DoubleOptional::EXISTS_AND_HAS_NOT;
						}

						// Makes the registered IDs exactly match the server snapshot while preserving emplaced worlds
						// whose IDs remain present.
						void sync(const std::vector<WorldId> &all_world_ids) {
							std::lock_guard lock{mutex};
							for (size_t i = 0; i < all_world_ids.size(); i++) {
								const auto has_here = has_unlocked_(all_world_ids[i]);

								if (!has_here) {
									const auto has_added = add_unlocked(all_world_ids[i]);
									assert(has_added);
								}
							}

							const auto all_ids = see_all_world_ids_unlocked_();
							for (const auto id : all_ids) {
								bool has_there = false;

								for (size_t i = 0; i < all_world_ids.size(); i++) {
									if (all_world_ids[i] == id) {
										has_there = true;
									}
								}

								if (!has_there) {
									const auto has_removed = remove_unlocked(id);
									assert(has_removed);
								}
							}
						}

						// Returns the stored world, distinguishing an unknown ID from a registered unemplaced world.
						MutableStoredWorld get_world(WorldId id) {
							std::lock_guard lock{mutex};
							if (!has_unlocked_(id)) {
								return {.world = nullptr, .inexistence_reason = WorldInexistenceReason::NO_EXISTS};
							}

							auto &world = worlds.at(id);

							if (!world) {
								return {.world = nullptr, .inexistence_reason = WorldInexistenceReason::NO_EMPLACED};
							}

							return {.world = world.value(), .inexistence_reason = std::nullopt};
						}

						// Returns a read-only stored world and distinguishes both nonexistence states.
						ImutableStoredWorld get_world(WorldId id) const {
							std::lock_guard lock{mutex};

							if (!has_unlocked_(id)) {
								return {.world = nullptr, .inexistence_reason = WorldInexistenceReason::NO_EXISTS};
							}

							const auto &world = worlds.at(id);

							if (!world) {
								return {.world = nullptr, .inexistence_reason = WorldInexistenceReason::NO_EMPLACED};
							}

							return {.world = world.value(), .inexistence_reason = std::nullopt};
						}

						// Copies a world into storage only if its ID is already registered.
						bool emplace(const World &world) {
							std::lock_guard lock{mutex};
							return emplace_unlocked_(world);
						}

						// Moves a world into storage only if its ID is already registered.
						bool emplace(World &&world) {
							std::lock_guard lock{mutex};
							return emplace_unlocked_(world);
						}

						// Registers a new world and stores it, failing if the ID is already present.
						bool emplace_and_register(World &&world) {
							std::lock_guard lock{mutex};

							if (has_unlocked_(world.get_id())) {
								return false;
							}

							const auto has_added = add_unlocked(world.get_id());
							assert(has_added);
							const auto has_emplaced = emplace_unlocked_(world);
							assert(has_emplaced);
							return true;
						}

						// Registers a copy of a new world, failing if the ID is already present.
						bool emplace_and_register(const World &world) {
							std::lock_guard lock{mutex};

							if (has_unlocked_(world.get_id())) {
								return false;
							}

							const auto has_added = add_unlocked(world.get_id());
							assert(has_added);
							const auto has_emplaced = emplace_unlocked_(world);
							assert(has_emplaced);
							return true;
						}

						// Returns a snapshot of all registered IDs.
						std::vector<WorldId> see_all_world_ids() const {

							std::lock_guard lock{mutex};
							return see_all_world_ids_unlocked_();
						}

						// Removes a registered ID and returns its world value when one was emplaced.
						std::optional<World> pop_world(WorldId id) {
							std::lock_guard lock{mutex};

							if (!has_unlocked_(id)) {
								return std::nullopt;
							}
							auto       world       = std::move(worlds.at(id));
							const auto has_removed = remove_unlocked(id);
							assert(has_removed);

							return world;
						}
				};


				enum class SetWorldOutput : uint8_t {
					NO_EXISTS,
					EXISTS_BUT_COULD_NOT,
					EXISTS_AND_COULD,
					ALREADY_IS_SET,
					SERVER_SIDE_ERROR // Used when the configuration request receives no server response.
				};

				enum class ClearCurrentWorldIdOutput : uint8_t {
					IS_NOT_SET,
					CLEANED
				};

				// Synchronizes through the client without modifying it, allowing wrappers such as SynchronizedClient
				// to compose synchronization behavior.
				template <AsClient ClientT> class WorldsStorageSynchronizer {
					private:

						ClientT &client;

						WorldStorage world_storage;


						std::optional<KShared::Functional::UniqueGift<World>> current_world = std::nullopt;
						mutable bool                                          current_world_is_taken_;


						mutable std::mutex mutex;

						// Connects the client if needed and throws when the connection cannot be established.
						void validate_is_connected_unlocked_() const {
							if (!client.connect()) {
								throw ClientError("The client of WorldsStorageSynchronizer should be connected");
							}
						}

						// Throws the supplied message when the client is disconnected.
						void validate_is_connected_unlocked_(const std::string &message) const {
							if (!client.is_connected()) {
								throw ClientError(message);
							}
						}

						// Fetches the server's world IDs and applies that snapshot to local storage.
						void sync_world_ids_unlocked_() {
							validate_is_connected_unlocked_(
								"The client of WorldsStorageSynchronizer should be connected to sync world IDs");

							const auto world_ids = Interpreters::System::get_all_world_ids(client);

							world_storage.sync(world_ids);
						}

						// Moves a registered world into the current-world slot and synchronizes it with the client.
						bool move_to_current_unlocked_(WorldId id) {
							const auto exists = world_storage.has(id);
							if (!exists) {
								return false;
							}

							auto world = world_storage.pop_world(id);

							if (!world) {
								current_world.emplace(World{id});
							} else {
								current_world.emplace(std::move(world.value()));
							}

							assert(current_world.has_value());
							assert(current_world->is_available());
							assert(!current_world->is_valueless_by_move_exception());
							assert(!world_storage.has(id));


							current_world.value().take().get().sync(client);

							return true;
						}

						// Moves the selected world back into storage and clears the current-world slot.
						bool move_current_to_storage_unlocked_() {
							if (!current_world) {
								return false;
							}

							auto world = current_world.value().extract();

							current_world.reset();

							const auto world_id = world.get_id();
							const auto has_done = world_storage.has(world_id)
								? world_storage.emplace(std::move(world))
								: world_storage.emplace_and_register(std::move(world));

							assert(has_done);
							return true;
						}


					public:


						// Initializes the synchronizer and imports IDs when the client is already connected.
						WorldsStorageSynchronizer(ClientT &client)
							: client(client) {


							if (client.is_connected()) {
								sync_world_ids_unlocked_();
							}
						}

						// Refreshes local world IDs after the client has connected.
						void sync_after_client_connects() {
							std::lock_guard lock{mutex};
							assert(client.is_connected());
							sync_world_ids_unlocked_();
						}

						// Reports whether the given world ID is present in local storage.
						bool has_world(WorldId id) const {
							std::lock_guard lock{mutex};
							return world_storage.has(id);
						}

						// Reports whether a world is currently selected.
						bool has_current_world() const {
							std::lock_guard lock{mutex};
							return current_world.has_value();
						}

						// Acquires a mutable lease for the current world, or returns empty when none is selected.
						std::optional<KShared::Functional::GiftLease<World>> see_current_world() {
							std::lock_guard lock{mutex};

							if (!current_world) {
								return std::nullopt;
							}
							return current_world->take();
						}

						// Acquires a read lease for the current world, or returns empty when none is selected.
						std::optional<KShared::Functional::GiftLease<const World>> see_current_world() const {
							std::lock_guard lock{mutex};

							if (!current_world) {
								return std::nullopt;
							}
							return current_world->take();
						}

						// Returns a snapshot of registered IDs without exposing storage while it is locked.
						std::vector<WorldId> see_all_world_ids() const {
							std::lock_guard lock{mutex};

							return world_storage.see_all_world_ids();
						}

						// Returns the selected world to storage, or reports that no world was selected.
						ClearCurrentWorldIdOutput clear_current_world() {
							std::lock_guard lock{mutex};

							if (!current_world.has_value()) {
								return ClearCurrentWorldIdOutput::IS_NOT_SET;
							}

							move_current_to_storage_unlocked_();
							return ClearCurrentWorldIdOutput::CLEANED;
						}

						// Selects and synchronizes a registered world unless another world is already selected.
						// A failed selection leaves the current-world slot unchanged.
						SetWorldOutput set_current_world(WorldId id) {
							std::lock_guard lock{mutex};
							if (current_world.has_value()) {
								return SetWorldOutput::ALREADY_IS_SET;
							}

							if (!world_storage.has(id)) {
								return SetWorldOutput::NO_EXISTS;
							}

							const auto has_configured = Interpreters::System::config(client, id);

							if (!has_configured) {
								return SetWorldOutput::SERVER_SIDE_ERROR;
							}

							if (!has_configured.value()) {
								return SetWorldOutput::EXISTS_BUT_COULD_NOT;
							}

							const auto has_been_moved = move_to_current_unlocked_(id);
							assert(has_been_moved);
							return SetWorldOutput::EXISTS_AND_COULD;
						}

						// whether the auto connect is actived, it automatically sets the created world as current
						// world. If the goal is creating a world and connecting after it, then it's better using the
						// auto connect = true, because it atomically connects on successful creation.
						std::optional<WorldId> create_world(const WorldPreset &preset, bool auto_connect) {
							std::lock_guard lock{mutex};

							auto world_id = Interpreters::System::create_world(client, preset, auto_connect);

							if (world_id && auto_connect) {
								move_to_current_unlocked_(world_id.value());
							}

							return world_id;
						}

						// Refreshes the local world-ID snapshot from the connected server.
						void sync() {
							std::lock_guard lock{mutex};
							sync_world_ids_unlocked_();
						}
				};

			} // namespace World
		} // namespace ClientSide
	} // namespace Networking
} // namespace Karkinolution
