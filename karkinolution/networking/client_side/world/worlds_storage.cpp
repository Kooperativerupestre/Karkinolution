#include <karkinolution/networking/client_side/world/worlds_storage.hpp>
#include <optional>

namespace Karkinolution {
	namespace Networking {
		namespace ClientSide {
			namespace World {} // namespace World

		} // namespace ClientSide
	} // namespace Networking
} // namespace Karkinolution

namespace Karkinolution {
	namespace Networking {
		namespace ClientSide {
			namespace World {

				bool WorldStorage::has_unlocked_(WorldId id) const {
					return worlds.contains(id);
				}

				bool WorldStorage::remove_unlocked(WorldId id) {
					if (!has_unlocked_(id)) {
						return false;
					}
					worlds.erase(id);
					return true;
				}

				bool WorldStorage::add_unlocked(WorldId id) {
					if (has_unlocked_(id)) {
						return false;
					}
					worlds[id] = std::nullopt;
					return true;
				}

				bool WorldStorage::emplace_unlocked_(const World &world) {
					if (!has_unlocked_(world.get_id())) {
						return false;
					}
					worlds[world.get_id()] = world;
					return true;
				}

				bool WorldStorage::emplace_unlocked_(World &&world) {
					if (!has_unlocked_(world.get_id())) {
						return false;
					}
					worlds[world.get_id()] = std::move(world);
					return true;
				}

				KShared::Functional::UpdateOutput WorldStorage::update_unlocked(const World &world) {
					if (!has_unlocked_(world.get_id())) {
						return KShared::Functional::UpdateOutput::DOES_NOT_EXIST;
					}

					const auto has_emplaced = emplace_unlocked_(world);
					assert(has_emplaced);
					return KShared::Functional::UpdateOutput::UPDATED;
				}

				std::vector<WorldId> WorldStorage::see_all_world_ids_unlocked_() const {
					std::vector<WorldId> ids;
					ids.reserve(worlds.size());

					for (const auto &[id, _] : worlds) {
						ids.push_back(id);
					}
					return ids;
				}

				bool WorldStorage::has(WorldId id) const {
					std::lock_guard lock{mutex};
					return worlds.contains(id);
				}

				KShared::Functional::DoubleOptional WorldStorage::get_state(WorldId id) const {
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

				void WorldStorage::sync(const std::vector<WorldId> &all_world_ids,
										std::optional<WorldId>      exclude_if_not_exists_id) {
					std::lock_guard lock{mutex};

					for (size_t i = 0; i < all_world_ids.size(); ++i) {
						if (exclude_if_not_exists_id && all_world_ids[i] == exclude_if_not_exists_id.value()) {
							continue;
						}

						if (!has_unlocked_(all_world_ids[i])) {
							const auto has_added = add_unlocked(all_world_ids[i]);
							assert(has_added);
						}
					}

					const auto all_ids = see_all_world_ids_unlocked_();
					for (const auto id : all_ids) {
						bool has_there = false;

						for (size_t i = 0; i < all_world_ids.size(); ++i) {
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

				MutableStoredWorld WorldStorage::get_world(WorldId id) {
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

				ImutableStoredWorld WorldStorage::get_world(WorldId id) const {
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

				bool WorldStorage::emplace(const World &world) {
					std::lock_guard lock{mutex};
					return emplace_unlocked_(world);
				}

				bool WorldStorage::emplace(World &&world) {
					std::lock_guard lock{mutex};
					return emplace_unlocked_(world);
				}

				bool WorldStorage::emplace_and_register(World &&world) {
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

				bool WorldStorage::emplace_and_register(const World &world) {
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

				std::vector<WorldId> WorldStorage::see_all_world_ids() const {
					std::lock_guard lock{mutex};
					return see_all_world_ids_unlocked_();
				}

				std::optional<World> WorldStorage::pop_world(WorldId id) {
					std::lock_guard lock{mutex};

					if (!has_unlocked_(id)) {
						return std::nullopt;
					}

					auto       world       = std::move(worlds.at(id));
					const auto has_removed = remove_unlocked(id);
					assert(has_removed);
					return world;
				}

				bool CurrentWorld::has_world() const {
					return world.has_value();
				}

				void CurrentWorld::assert_invariants_after_successful_move() const {
					assert(world.has_value());
					assert(world->is_available());
					assert(!world->is_valueless_by_move_exception());
				}

				std::optional<World> CurrentWorld::extract() {
					if (!world) {
						return std::nullopt;
					}

					auto w = world->extract();

					assert(!world->is_valueless_by_move_exception());
					id.reset();
					world.reset();
					return w;
				}

			} // namespace World
		} // namespace ClientSide
	} // namespace Networking
} // namespace Karkinolution
