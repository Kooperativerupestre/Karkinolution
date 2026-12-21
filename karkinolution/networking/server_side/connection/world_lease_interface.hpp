#pragma once

#include "karkinolution/world/world.hpp"
#include "shared/ownership/unique_gift.hpp"

#include <cstddef>
#include <cstdint>
#include <karkinolution/networking/server_side/connection/world_slot.hpp>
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

						/*
							The count here solves a problem with Connection. Since Connection bases its event
						   synchronization on a specific world, we need a way to track every world attach/detach
						   operation and assign each one a unique ID. The first approach considered was using a raw
						   pointer to store the address of the registered world. However, due to the possibility of
						   a world being destroyed and a subsequent world occupying the same memory address in
						   exceptional cases, we considered using the world's own ID instead. However, there are
							cases where the same connection can disconnect from and reconnect to the very same
						   world. Even then, the events would not be cleared, which is incorrect. Switching worlds
						   must clear the events. The solution was to introduce this counter, which is incremented
						   on every operation, ensuring that every attach produces a new identifier.

							We currently don't need to make this counter thread-safe because this class (and all
						   server-side classes, especially Connection) rely on the assumption that the same thread
						   processing the world's frames will also process the io_context.
						*/
						std::uint64_t count_ = 0;
						WorldSlot    &world_slot_;

					public:

						explicit WorldLeaseInterface(WorldSlot &world_slot);

						bool          has_world() const;
						std::uint64_t count() const;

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
