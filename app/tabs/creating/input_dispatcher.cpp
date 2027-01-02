#include "app/tabs/creating/input_dispatcher.hpp"

#include "app/aliases.hpp"
#include "app/commanders/creature.hpp"
#include "app/errors.hpp"
#include "app/logger.hpp"
#include "app/world_environment.hpp"
#include "app/world_types.hpp"
#include "karkinolution/networking/client_side/world/aliases.hpp"
#include "shared/math/physic/vec/model.hpp"

#include <format>
#include <optional>
#include <string>

namespace KApp::Tabs::Creating {
	std::optional<Vec2> InputDispatcher::to_vec(const std::string &x_text, const std::string &y_text) {
		Vec2 position{};
		try {
			std::size_t  x_consumed = 0;
			std::size_t  y_consumed = 0;
			const double x          = std::stod(x_text, &x_consumed);
			const double y          = std::stod(y_text, &y_consumed);
			if (x_consumed != x_text.size() || y_consumed != y_text.size()) {
				app_logger.log<LogLevel::Error>("position contains non-numeric characters");
				return std::nullopt;
			}
			position.x = x;
			position.y = y;

		} catch (const std::exception &) {
			app_logger.log<LogLevel::Error>("Creature position X and Y must be valid numbers");
			return std::nullopt;
		}
		return position;
	}

	std::optional<Creature> InputDispatcher::make_creature(WorldEnvironment  &environment,
														   World             &world,
														   const std::string &i_gender,
														   const std::string &i_species,
														   const std::string &i_name,
														   const std::string &i_position_x,
														   const std::string &i_position_y) {
		std::optional<Gender> gender = std::nullopt;

		if (i_gender == "Female") {
			gender.emplace(Gender::FEMALE);
		} else if (i_gender == "Male") {
			gender.emplace(Gender::MALE);
		} else if (i_gender == "Random") {
			gender = std::nullopt;
		} else {
			throw KApp::AppError(std::format("Invalid gender: {}", i_gender));
			return std::nullopt;
		}

		std::optional<CreatureSpecies> species;

		if (i_species == "Crab") {
			species.emplace(CreatureSpecies::CRAB);
		} else if (i_species == "Hippopotamus") {
			species.emplace(CreatureSpecies::HIPPOPOTAMUS);
		} else if (i_species == "Fish") {
			species.emplace(CreatureSpecies::FISH);
		} else if (i_species == "Crocodile") {
			species.emplace(CreatureSpecies::CROCODILE);
		} else if (i_species == "Random") {
			species = std::nullopt;
		} else {
			throw KApp::AppError(std::format("Invalid species: {}", i_species));
			return std::nullopt;
		}

		std::optional<Vec2> position;

		if (i_position_x.empty() && i_position_y.empty()) {
			position = std::nullopt;
		} else if (!i_position_x.empty() && !i_position_y.empty()) {
			position = to_vec(i_position_x, i_position_y);
			// The only reason position could be empty despite both inputs being provided is a validation error.
			if (!position) {
				return std::nullopt;
			}
		} else {
			app_logger.log<LogLevel::Error>(
				std::format("Both position fields must be filled, or both must be left empty"));
			return std::nullopt;
		}

		if (i_name.empty()) {
			return Commanders::Creature::make_creature(environment, world, gender, species, position, std::nullopt);
		} else {
			return Commanders::Creature::make_creature(environment, world, gender, species, position, i_name);
		}
	}
} // namespace KApp::Tabs::Creating
