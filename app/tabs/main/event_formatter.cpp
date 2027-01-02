#include "app/tabs/main/event_formatter.hpp"

#include <format>
#include <string>
#include <variant>

namespace KApp::Tabs::Main {
	std::string format_event(const Event &event, const World &world) {
		return std::visit(
			[&world](const auto &payload) -> std::string {
				using Payload = std::decay_t<decltype(payload)>;
				if constexpr (std::is_same_v<Payload,
											 Karkinolution::Networking::Frames::World::Interpreters::Models::Events::
												 DeathEvent::Death>) {
					const auto opt_creature = world.get_a_creature(payload.id);

					std::string label;
					if (!opt_creature) {
						label = payload.id;
					} else {
						label = opt_creature->name;
					}
					return std::format("[Tick {}] Death: creature#{}", payload.tick_that_happened, label);

				} else if constexpr (std::is_same_v<Payload,
													Karkinolution::Networking::Frames::World::Interpreters::Models::
														Events::AttackEvent::Attack>) {
					const auto &attacker = world.get_a_creature(payload.attacker_id);
					const auto &attacked = world.get_a_creature(payload.attacked_id);

					std::string attacker_name;
					std::string attacked_name;

					if (!attacker) {
						attacker_name = "Unknown creature";
					} else {
						attacker_name = attacker->name;
					}

					if (!attacked) {
						attacked_name = "Unknown creature";
					} else {
						attacked_name = attacked->name;
					}

					return std::format("[Tick {}] Attack: {} dealt {} damage to {}",
									   payload.tick_that_happened,
									   attacker_name,
									   payload.effective_damage,
									   attacked_name);
				}
			},
			event.value());
	}
} // namespace KApp::Tabs::Main
