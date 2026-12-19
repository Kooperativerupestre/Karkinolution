#pragma once

#include "app/world_types.hpp"

#include <algorithm>
#include <charconv>
#include <format>
#include <magic_enum/magic_enum.hpp>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace KApp {
	// The view searches only the selected CurrentWorld snapshot; it never requests creature data from the server.
	inline const Creature* find_creature_by_id(const std::vector<Creature> &creatures,
											   const std::string_view       entered_id) {
		if (entered_id.empty()) {
			return nullptr;
		}

		OrganismId creature_id{};
		const auto [end, error] =
			std::from_chars(entered_id.data(), entered_id.data() + entered_id.size(), creature_id);
		if (error != std::errc{} || end != entered_id.data() + entered_id.size() || creature_id <= 1) {
			return nullptr;
		}

		const auto found = std::find_if(creatures.begin(), creatures.end(), [creature_id](const Creature &creature) {
			return creature.id == creature_id;
		});
		return found != creatures.end() ? &*found : nullptr;
	}

	// The view searches only the selected CurrentWorld snapshot; it never requests creature data from the server.
	inline std::vector<std::vector<std::string>> make_creature_details_rows(const std::vector<Creature> &creatures,
																			const std::string_view       entered_id) {
		if (entered_id.empty()) {
			return {};
		}

		OrganismId creature_id{};
		const auto [end, error] =
			std::from_chars(entered_id.data(), entered_id.data() + entered_id.size(), creature_id);
		if (error != std::errc{} || end != entered_id.data() + entered_id.size() || creature_id <= 1) {
			return {{"⚠ ID", "Enter a valid creature ID."}};
		}

		const auto* found = find_creature_by_id(creatures, entered_id);
		if (found == nullptr) {
			return {{"ID", "Not found in the current world."}};
		}

		const auto stat_value = [](const auto &stat) {
			return std::format("{} (min {}, max {})", stat.value, stat.min, stat.max);
		};
		return {{"🆔 ID", std::to_string(found->id)},
				{"♂♀ Gender", std::string{magic_enum::enum_name(found->gender)}},
				{"♦ Species", std::string{magic_enum::enum_name(found->specie)}},
				{"→ Position", std::format("({}, {})", found->position.x, found->position.y)},
				{"▤ Name", found->name},
				{"◇ Width", std::format("{} m", found->morphology.size.width.value)},
				{"◇ Height", std::format("{} m", found->morphology.size.height.value)},
				{"Mass", std::format("{} kg", found->morphology.mass.value)},
				{"♥ Life", stat_value(found->vital.life)},
				{"♥ Health", stat_value(found->vital.health)},
				{"☀ Energy", stat_value(found->metabolism.energy)},
				{"☀ Reserved energy", stat_value(found->metabolism.reserved_energy)},
				{"◉ Intent time", std::to_string(found->brain.intent.time)},
				{"☯ Intent", std::string{magic_enum::enum_name(found->brain.intent.type)}},
				{"◉ Age", std::format("{}", found->age)}};
	}
} // namespace KApp
