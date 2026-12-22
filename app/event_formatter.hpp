#pragma once

#include "app/world_types.hpp"

#include <format>
#include <string>
#include <unordered_map>
#include <variant>

namespace KApp {
	// Formats a received world event into a human-readable console line, substituting known creature names.
	inline std::string format_event(const Event                                       &event,
									const std::unordered_map<OrganismId, std::string> &creature_names) {
		return std::visit(
			[&creature_names](const auto &payload) -> std::string {
				using Payload = std::decay_t<decltype(payload)>;
				if constexpr (std::is_same_v<Payload,
											 Karkinolution::Networking::Frames::World::Interpreters::Models::Events::
												 DeathEvent::Death>) {
					const auto        it = creature_names.find(payload.id);
					const std::string label =
						(it != creature_names.end() && !it->second.empty()) ? it->second : std::to_string(payload.id);
					return std::format("[Tick {}] Death: creature #{}", payload.tick_that_happened, label);
				}
			},
			event.value());
	}
} // namespace KApp
