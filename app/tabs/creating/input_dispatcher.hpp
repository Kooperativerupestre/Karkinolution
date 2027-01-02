#pragma once

#include "app/aliases.hpp"
#include "app/world_environment.hpp"
#include "shared/math/physic/vec/model.hpp"

#include <app/world_types.hpp>
#include <optional>
#include <string>

namespace KApp::Tabs::Creating {
	// InputDispatcher exists to separate a layer that was previously too heavily
	// concentrated in the MainTabViewer: defining how inputs received from the user should
	// be translated into calls to the Commander.
	//
	// The general rule for determining when to throw an exception and when to log is:
	//
	// If the error can commonly be made by a user:
	// Example: instead of entering a number, they enter text -> Log.
	//
	// If the error is impossible by design:
	// Example: the user provides an invalid gender -> Exception
	// (because this should not even be possible).

	class InputDispatcher {
		private:

			// To avoid spreading conversion logic everywhere.
			// If there are no valid characters, it does not throw an exception for a
			// validation error: it simply logs the error and returns std::nullopt.
			static std::optional<Vec2> to_vec(const std::string &x, const std::string &y);

		public:

			/* Gender contract:

				Male -> Gender::Male
				Female -> Gender::Female
				Random -> sends std::nullopt to the Commander.

			Species contract:

				Crab -> Species::Crab
				Hippopotamus -> Species::Hippopotamus
				Fish -> Species::Fish
				Crocodile -> Species::Crocodile
				Random -> sends std::nullopt to the Commander.

			Name contract:

				If a value is provided: the name is sent.
				If no value is provided: sends std::nullopt (a name will be generated randomly).

			Position contract:

				If both fields are filled: sends the position.
				If only one is filled: logs an error.
				If neither is filled: sends std::nullopt, which becomes (0, 0).

			Note: For enum validation errors (such as an invalid gender),
			an explicit exception must be thrown because, by default, this type
			of error should be impossible for the caller to produce.

			Why receive a World when we could retrieve it from the WorldEnvironment?

			Because I believe the caller should have explicit control over when to
			acquire the world's GiftLease, how to manage it, and when to release it.
			*/
			static std::optional<Creature> make_creature(WorldEnvironment  &environment,
														 World             &world,
														 const std::string &gender,
														 const std::string &species,
														 const std::string &name,
														 const std::string &position_x,
														 const std::string &position_y);
	};
} // namespace KApp::Tabs::Creating
