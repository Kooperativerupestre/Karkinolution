#pragma once

#include "app/aliases.hpp"
#include "app/commanders/concepts.hpp"
#include "app/graphics/drawer.hpp"
#include "app/logger.hpp"
#include "opsiamethystos/graphics/panel/components/board.hpp"
#include "opsiamethystos/graphics/panel/components/component.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/button.hpp"
#include "opsiamethystos/graphics/panel/layout/layout.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"
#include "shared/core/color.hpp"
#include "shared/functional/optional_reference.hpp"

#include <app/commanders/creature.hpp>
#include <app/world_environment.hpp>
#include <cstddef>
#include <iostream>
#include <karkinolution/networking/client_side/world/world.hpp>
#include <karkinolution/networking/client_side/world/worlds_storage.hpp>
#include <memory>
#include <opsiamethystos/graphics/models/models.hpp>
#include <stdexcept>
#include <string>

namespace KApp {


	class Viewer {
		private:

			WorldEnvironment &environment;

			ComponentsStorage components;

			Panel &panel;

			void reserve_components() {

				// Connection status label -> Label
				components.emplace(
					0,
					Component{Label{Math::Geometry::Rectangle{Math::Geometry::Position{0.0f, 0.0f}, 160, 160},
									"Disconnected",
									KShared::Colors::Presets::White,
									KShared::Colors::Presets::Green,
									20}});

				// Connect/Disconnect button -> RectangleButton
				components.emplace(
					1,
					Component{Button{Math::Geometry::Rectangle{Math::Geometry::Position{0.0f, 0.0f}, 100, 100},
									 [this]() {
										 environment.connect();
									 },
									 ButtonStyles{KShared::Colors::Presets::White,
												  KShared::Colors::Presets::DarkGray,
												  KShared::Colors::Presets::Gray},
									 "Connect",
									 KShared::Colors::Presets::Green,
									 20}});

				// Create creature button


				components.emplace(
					2,
					Component{Button{
						Math::Geometry::Rectangle{Math::Geometry::Position{0.0f, 0.0f}, 100, 100},
						[this]() {
							environment.throw_if_no_connected(
								"To make a creature, the environment should be connected");

							auto current_world = environment.take_current_world();
							if (!current_world) {
								throw std::runtime_error("No current world is selected");
							}
							const auto has_created =
								Commanders::Creature::make_creature(environment, current_world->get()).has_value();
							if (has_created) {
								app_logger.log<LogLevel::Info>("Created creature");
							} else {
								app_logger.log<LogLevel::Info>("Could not create creature");
							}
						},
						ButtonStyles{KShared::Colors::Presets::White,
									 KShared::Colors::Presets::Gray,
									 KShared::Colors::Presets::Purple},
						"Make creature",
						KShared::Colors::Presets::Gold,
						20}});
			}

			template <typename T> T &get_component(std::size_t index) {
				return std::get<T>(components.share(index).value()->get_data());
			}

			void update_components() {
				// slot 0 -> connection status
				{
					auto &status = get_component<Label>(0);
					if (environment.is_connected()) {

						status.set_text("Connected");
						status.set_text_color(KShared::Colors::Presets::Green);
					}

					else {
						status.set_text("Disconnected");
						status.set_text_color(KShared::Colors::Presets::Red);
					}
				}

				// slot 1 -> connect/disconnect button

				{
					auto &button = get_component<Button>(1);

					if (environment.is_connected()) {
						button.set_text("Disconnect");
						button.set_text_color(KShared::Colors::Presets::Red);
						button.set_callback([this] {
							environment.disconnect();
						});
					} else {
						button.set_text("Connect");
						button.set_text_color(KShared::Colors::Presets::Green);
						button.set_callback([this] {
							environment.connect();
						});
					}
				}
			}

		public:

			Viewer(WorldEnvironment &environment, Panel &panel)
				: environment(environment)
				, components(10)
				, panel(panel) {
				reserve_components();

				panel.add(components.share(0).value());
				panel.add(components.share(1).value());
				panel.add(components.share(2).value());

				update_components();

				namespace Layout = Opsiamethystos::Graphics::Panel::Layout;
				namespace Font   = Opsiamethystos::Drivers::Font;

				// The status text switches between "Connected" and "Disconnected". Reserving the width of
				// the widest one keeps the slot stable, so the buttons next to it do not move.
				const auto status_width = Font::measure_text("Disconnected", 20).width;

				panel.set_layout(
					Layout::row({Layout::content(components.share(0).value(), {.width = status_width, .height = 100}),
								 Layout::content(components.share(1).value()),
								 Layout::content(components.share(2).value())},
								{.spacing = 10, .cross_align = Layout::CrossAlign::START}));
			}

			void run() {
				update_components();
			};
	};

	class Synchronizer {
		private:


			WorldEnvironment           environment;
			std::shared_ptr<Component> board_component;
			Viewer                     viewer;
			Graphics::Drawer           drawer;

		public:

			Synchronizer(Panel &panel)
				: board_component(std::make_shared<Component>(Opsiamethystos::Graphics::Panel::Components::Board{
					  Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, 300, 300}}))
				, viewer(environment, panel)
				, drawer(300,
						 300,
						 std::get<Opsiamethystos::Graphics::Panel::Components::Board>(board_component->get_data())) {
				panel.add(board_component);
			}

			bool has_current_world() const {
				return environment.has_current_world();
			}

			bool is_connected() const {
				return environment.is_connected();
			}

			void connect() {
				environment.connect();
			}

			void disconnect() {
				environment.disconnect();
			}

			void run() {
				viewer.run();
				if (const auto world = environment.take_current_world()) {
					drawer.draw(world->get());
				}
			}
	};
} // namespace KApp
