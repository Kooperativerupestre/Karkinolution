#pragma once

#include "karkinolution/world/world.hpp"
#include "shared/ownership/unique_gift.hpp"

#include <optional>

namespace Karkinolution {
	namespace Networking {
		namespace ServerSide {
			namespace Connection {
				/// Controlled capability wrapper around Connection's private world_ lease slot.
				///
				/// Why this exists instead of exposing `std::optional<GiftLease<World>>&`:
				/// - `WorldSession` only needs to check presence (`has_world()`) and read/mutate the
				///   leased `World` (`world()`), without being able to replace or reset the lease.
				/// - `SimulationAdapter` can only transition ownership via `attach()` and `detach()`,
				///   preventing silent lease overwrites that would leak ownership entries in
				///   `Simulation::registry`.
				/// - Concurrency safety within a single `Connection` is guaranteed because
				///   `Connection::receive()` processes frames sequentially (the next `async_read_some`
				///   is only armed after `protocol_session.receive()` returns), so `WorldSession` and
				///   `SystemSession` never access `world_lease_` concurrently.
				class WorldLeaseInterface {
					private:

						std::optional<KShared::Ownership::GiftLease<World::World>> &world_lease_;

					public:

						explicit WorldLeaseInterface(
							std::optional<KShared::Ownership::GiftLease<World::World>> &world_lease);

						bool has_world() const;

						/// Returns a reference to the leased world for `WorldSession` request handling.
						/// Throws if no world is currently attached so callers cannot dereference an empty slot.
						World::World       &world();
						const World::World &world() const;

						/// Attaches a newly acquired lease to the connection.
						/// Rejects overwriting an already-active lease so the previous world must be
						/// explicitly detached and released through `Simulation` first.
						void attach(KShared::Ownership::GiftLease<World::World> &&lease);

						/// Transfers ownership of the active lease out of the connection without destroying it.
						///
						/// Why move-out instead of `reset()` here:
						/// The `GiftLease` must stay alive until `Simulation::release_world()` acquires
						/// `Simulation::mutex` and erases the `registry` entry; destroying it earlier would
						/// return the world to `WorldStorage` before the registry is cleared, allowing another
						/// connection to race in `take_world()`.
						std::optional<KShared::Ownership::GiftLease<World::World>> detach();
				};

			}; // namespace Connection
		} // namespace ServerSide
	} // namespace Networking
} // namespace Karkinolution
