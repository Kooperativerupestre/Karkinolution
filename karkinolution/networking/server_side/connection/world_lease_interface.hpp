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
						O count aqui resolve um problema da Connection. Como a connection basea a sincronização de
						eventos de um world específico, a gente precisa de alguma forma de pegar todo attach/detach de
						world, e atribuir à ele um id único. A primeira hipótese que foi formulada, foi utilizar um
						ponteiro cru que guardava o endereço do mundo registrado. Porém, por conta do ponteiro ter um
						World, e por conta de casos excepcionais onde o endereço de memória de um world anterior pode
						ser igual ao próximo, foi pensando em utilizar o próprio id do mundo. Porém, tem casos aonde,
						uma mesma conexão, pode se desconectar e conectar no mesmo mundo. E ainda sim, os eventos não
						seriam limpados, o que tá errado. Trocou de mundo, limpa evento. A solução foi criar esse
						contador, que é aumentado a cada operação, fazendo com que, todo attach produza um identificador
						novo.

						Atualmente, não precisamos deixar esse count thread-safe porque essa classe (e todas as classes
						de server-side, principalmente connection), se baseiam na premissa que a mesma thread que
						processa os frames do world, vai processar o io_context.
						*/
						std::uint64_t count_;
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
