#pragma once

#include "karkinolution/logger.hpp"
#include "karkinolution/networking/client_side/client/client.hpp"
#include "karkinolution/networking/client_side/error.hpp"
#include "karkinolution/networking/client_side/interpreters/concepts.hpp"
#include "karkinolution/networking/client_side/interpreters/system.hpp"
#include "karkinolution/networking/client_side/world/world.hpp"
#include "shared/core/error.hpp"
#include "shared/functional/data_structures.hpp"
#include "shared/functional/double_optional_output_enum.hpp"
#include "shared/functional/optional_reference.hpp"
#include "shared/functional/update_output_enum.hpp"
#include "shared/ownership/unique_gift.hpp"

#include <cassert>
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
						bool has_unlocked_(WorldId id) const;

						// Removes a registered ID without acquiring the storage mutex.
						bool remove_unlocked(WorldId id);

						// Adds a world ID only when it is not already registered.
						bool add_unlocked(WorldId id);

						// Replaces the stored world when its ID is already registered.
						bool emplace_unlocked_(const World &world);
						bool emplace_unlocked_(World &&world);

						// Replaces an already registered world and reports whether the ID was found.
						KShared::Functional::UpdateOutput update_unlocked(const World &world);

						// Copies all registered IDs without acquiring the storage mutex.
						std::vector<WorldId> see_all_world_ids_unlocked_() const;

					public:

						// Reports whether the given ID is registered.
						bool has(WorldId id) const;

						// Reports whether an ID is unknown, registered without a world, or emplaced.
						KShared::Functional::DoubleOptional get_state(WorldId id) const;

						// Makes the registered IDs exactly match the server snapshot while preserving emplaced worlds
						// whose IDs remain present. The excluded ID tells the synchronizer which ID should not be
						// added to the ID list, even if it exists on the server.
						// This functionality was conceived after noticing that get_all_world_ids on the server
						// continued returning the ID of a world already selected as current, violating the invariant
						// that an ID cannot exist in both WorldStorage and current at the same time.
						void sync(const std::vector<WorldId> &all_world_ids,
								  std::optional<WorldId>      exclude_if_not_exists_id = std::nullopt);

						// Returns the stored world, distinguishing an unknown ID from a registered unemplaced world.
						MutableStoredWorld get_world(WorldId id);

						// Returns a read-only stored world and distinguishes both nonexistence states.
						ImutableStoredWorld get_world(WorldId id) const;

						// Copies a world into storage only if its ID is already registered.
						bool emplace(const World &world);

						// Moves a world into storage only if its ID is already registered.
						bool emplace(World &&world);

						// Registers a new world and stores it, failing if the ID is already present.
						bool emplace_and_register(World &&world);

						// Registers a copy of a new world, failing if the ID is already present.
						bool emplace_and_register(const World &world);

						// Returns a snapshot of all registered IDs.
						std::vector<WorldId> see_all_world_ids() const;

						// Removes a registered ID and returns its world value when one was emplaced.
						std::optional<World> pop_world(WorldId id);
				};

				;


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

				// This class represents a wrapper built on top of UniqueGift, whose purpose is to provide a
				// simple interface that automatically handles the invariants of a current world
				// and client-based synchronization.
				class CurrentWorld {
					private:

						std::optional<KShared::Ownership::UniqueGift<World>> world = std::nullopt;

						// The world's ID is stored separately from the world itself so that ID retrieval operations
						// do not need to deal with UniqueGift/Leases.
						std::optional<WorldId> id = std::nullopt;

						void assert_invariants_after_successful_move() const;

						template <CanRequestWorldScope T> void sync(T &client) {
							assert(world.has_value() && "The current world should be set before sync");
							assert(world->is_takeable()
								   && "The current world should be takeable (UniqueGift) before sync");
							world->take()->sync(client);
						}

						template <CanRequestWorldScope T> void load(T &client) {
							assert(world.has_value() && "The current world should be set before load");
							assert(world->is_takeable()
								   && "The current world should be takeable (UniqueGift) before load");
							// The first call loads the complete server snapshot, including existing
							// creatures and soils. Once that initial load has happened, load()
							// declines to run again and sync() keeps the local world updated.
							if (!world->take()->load(client)) {
								world->take()->sync(client);
							}
						}

					public:

						CurrentWorld() {}

						bool has_world() const;

						explicit operator bool() const noexcept {
							return world.has_value();
						}

						std::optional<WorldId> get_id() const {
							return id;
						}

						// This operation is idempotent and is similar to UniqueGift's extract.
						// It takes the current world and moves it out.
						std::optional<World> extract();

						// This operation is idempotent. To move a world into the current-world slot,
						// the current world must be empty.
						// This operation is ideally used when you already have the world ready,
						// but it still synchronizes the emplaced world.
						template <CanRequestWorldScope T> bool move(World &&new_world, T &client) {
							if (has_world()) {
								return false;
							}
							id = new_world.get_id();
							world.emplace(std::move(new_world));
							assert_invariants_after_successful_move();
							load(client);
							return true;
						}

						template <CanRequestWorldScope T> bool move(WorldId new_id, T &client) {
							if (has_world()) {
								return false;
							}
							id = new_id;
							world.emplace(World{new_id});
							assert_invariants_after_successful_move();
							load(client);
							return true;
						}

						std::optional<KShared::Ownership::GiftLease<World>> take() {
							if (!has_world()) {
								return std::nullopt;
							}
							return world->take();
						}

						std::optional<KShared::Ownership::GiftLease<const World>> take() const {
							if (!has_world()) {
								return std::nullopt;
							}
							return world->take();
						}
				};

				// Synchronizes through the client without modifying it, allowing wrappers such as SynchronizedClient
				// to compose synchronization behavior.
				template <AsClient ClientT> class WorldsStorageSynchronizer {
					private:

						ClientT &client;

						WorldStorage world_storage;


						CurrentWorld current_world;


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

						// Fetches the server's world IDs and applies that snapshot to local storage,
						// using the current-world ID exclusion functionality when necessary.
						void sync_world_ids_unlocked_() {
							validate_is_connected_unlocked_(
								"The client of WorldsStorageSynchronizer should be connected to sync world IDs");

							const auto world_ids = Interpreters::System::get_all_world_ids(client);

							world_storage.sync(world_ids, current_world.get_id());
						}

						// An invariant of this class is that a world must never exist simultaneously
						// in current world and storage. This check handles that.
						bool current_world_existence_is_broken_unlocked_(WorldId id) const {
							if (!current_world) {
								return false;
							}

							if (world_storage.has(current_world.get_id().value())) {
								return true;
							}
							return false;
						}

						// Moves a registered world into the current-world slot and synchronizes it with the client.
						// This function assumes that the world is already inserted into storage.
						// It is not ideal for the creation function, which uses auto_connect.
						bool move_existent_world_to_current_unlocked_(WorldId id) {
							const auto exists = world_storage.has(id);
							if (!exists) {
								return false;
							}

							auto world = world_storage.pop_world(id);

							if (!world) {
								current_world.move(id, client);
							} else {
								current_world.move(std::move(*world), client);
							}

							assert(!current_world_existence_is_broken_unlocked_(id));
							return true;
						}

						// Moves the received world into current. The world must not exist in storage.
						bool move_inexistent_world_to_current_unlocked_(World &&world) {
							if (world_storage.has(world.get_id())) {
								return false;
							}

							return current_world.move(world, client);
						}

						bool move_inexistent_world_to_current_unlocked_(WorldId id) {
							return current_world.move(id, client);
						}

						// Moves the selected world back into storage and clears the current-world slot.
						bool move_current_to_storage_unlocked_() {
							if (!current_world) {
								return false;
							}

							auto world = current_world.extract().value();


							const auto has_done = world_storage.emplace_and_register(world);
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
							return current_world.has_world();
						}

						// Acquires a mutable lease for the current world, or returns empty when none is selected.
						std::optional<KShared::Ownership::GiftLease<World>> see_current_world() {
							std::lock_guard lock{mutex};

							return current_world.take();
						}

						// Acquires a read lease for the current world, or returns empty when none is selected.
						std::optional<KShared::Ownership::GiftLease<const World>> see_current_world() const {
							std::lock_guard lock{mutex};

							return current_world.take();
						}

						// Returns a snapshot of registered IDs without exposing storage while it is locked.
						std::vector<WorldId> see_all_world_ids() const {
							std::lock_guard lock{mutex};

							return world_storage.see_all_world_ids();
						}

						// Returns the selected world to storage, or reports that no world was selected.
						ClearCurrentWorldIdOutput clear_current_world() {
							std::lock_guard lock{mutex};

							if (!current_world.has_world()) {
								return ClearCurrentWorldIdOutput::IS_NOT_SET;
							}

							const auto has_been_moved = move_current_to_storage_unlocked_();
							assert(has_been_moved);
							return ClearCurrentWorldIdOutput::CLEANED;
						}

						// Selects and synchronizes a registered world unless another world is already selected.
						// A failed selection leaves the current-world slot unchanged.
						SetWorldOutput set_current_world(WorldId id) {
							std::lock_guard lock{mutex};
							if (current_world.has_world()) {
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

							const auto has_been_moved = move_existent_world_to_current_unlocked_(id);
							assert(has_been_moved);
							return SetWorldOutput::EXISTS_AND_COULD;
						}

						// whether the auto connect is actived, it automatically sets the created world as current
						// world. If the goal is creating a world and connecting after it, then it's better using the
						// auto connect = true, because it atomically connects on successful creation.
						std::optional<WorldId> create_world(const WorldPreset &preset, bool auto_connect) {
							std::lock_guard lock{mutex};

							auto world_id = Interpreters::System::create_world(client, preset, auto_connect);


							if (world_id) {
								logger.log<LogLevel::Debug>(
									"(On WorldsStorageSynchronizer), the world has been created");
							} else {
								logger.log<LogLevel::Debug>(
									"(On WorldsStorageSynchronizer), the world has not been created");
							}

							if (world_id && auto_connect) {
								const auto has_been_moved =
									move_inexistent_world_to_current_unlocked_(world_id.value());
								assert(has_been_moved);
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
