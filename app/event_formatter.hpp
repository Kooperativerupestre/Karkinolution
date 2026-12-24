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
				} else if constexpr (std::is_same_v<Payload,
													Karkinolution::Networking::Frames::World::Interpreters::Models::
														Events::AttackEvent::Attack>) {
					const auto        attacker      = creature_names.find(payload.attacker_id);
					const auto        attacked      = creature_names.find(payload.attacked_id);
					const std::string attacker_name = (attacker != creature_names.end() && !attacker->second.empty())
						? attacker->second
						: "Unknown creature";
					const std::string attacked_name = (attacked != creature_names.end() && !attacked->second.empty())
						? attacked->second
						: "Unknown creature";
					return std::format("[Tick {}] Attack: {} dealt {} damage to {}",
									   payload.tick_that_happened,
									   attacker_name,
									   payload.effective_damage,
									   attacked_name);
				}
			},
			event.value());
	}
} // namespace KApp
