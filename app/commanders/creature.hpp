#pragma once

#include "app/logger.hpp"
#include "karkinolution/networking/client_side/interpreters/concepts.hpp"
#include "karkinolution/networking/client_side/world/aliases.hpp"
#include "karkinolution/networking/client_side/world/commanders/creature.hpp"

#include <app/aliases.hpp>
#include <app/commanders/concepts.hpp>
#include <app/networking/concepts.hpp>
#include <app/world_types.hpp>
#include <cassert>
#include <optional>
#include <shared/math/physic/vec/model.hpp>
#include <string>

namespace KApp {

	namespace Commanders {
		namespace Creature {

			using Gender  = Karkinolution::Networking::ClientSide::World::Gender;
			using Species = Karkinolution::Networking::ClientSide::World::CreatureSpecies;

			// A missing gender is intentional: the server chooses a random gender.
			template <CanHandleConnectionsAndRequestWorld T>
			std::optional<WorldTypes::Creature> make_creature(T                                      &client,
															  World                                  &world,
															  std::optional<Gender>                   gender,
															  std::optional<Species>                  species,
															  std::optional<KShared::Math::Vec::Vec2> position,
															  const std::optional<std::string> &name = std::nullopt) {

				if (!client.is_connected()) {
					app_logger.log<LogLevel::Error>(
						"The client should be connected to call Commanders::Creature::make_creature");
				}
				const auto creature =
					Karkinolution::Networking::ClientSide::World::Commanders::Creature::make_creature(client,
																									  world,
																									  gender,
																									  species,
																									  position,
																									  name);
				return creature;
			}
		} // namespace Creature
	} // namespace Commanders
} // namespace KApp
