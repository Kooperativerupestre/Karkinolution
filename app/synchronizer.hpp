#pragma once

#include "app/aliases.hpp"
#include "app/commanders/concepts.hpp"
#include "app/graphics/drawer.hpp"
#include "app/input_dispatcher.hpp"
#include "app/logger.hpp"
#include "opsiamethystos/graphics/panel/components/board.hpp"
#include "opsiamethystos/graphics/panel/components/component.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/button.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/drop_box.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/text_input.hpp"
#include "opsiamethystos/graphics/panel/components/medium_level/table.hpp"
#include "opsiamethystos/graphics/panel/layout/layout.hpp"
#include "opsiamethystos/graphics/panel/tabs_manager.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"
#include "shared/core/color.hpp"
#include "shared/functional/optional_reference.hpp"

#include <app/commanders/creature.hpp>
#include <app/commanders/world.hpp>
#include <app/creature_details.hpp>
#include <app/world_environment.hpp>
#include <cassert>
#include <cstddef>
#include <format>
#include <iostream>
#include <karkinolution/networking/client_side/world/world.hpp>
#include <karkinolution/networking/client_side/world/worlds_storage.hpp>
#include <magic_enum/magic_enum.hpp>
#include <memory>
#include <opsiamethystos/graphics/models/models.hpp>
#include <optional>
#include <shared/math/physic/vec/model.hpp>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace KApp {


	class MainTabViewer {
		private:

			using Gender  = Karkinolution::Networking::ClientSide::World::Gender;
			using Species = Karkinolution::Networking::ClientSide::World::CreatureSpecies;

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
									24}});

				// Connect/Disconnect button -> RectangleButton
				components.emplace(
					1,
					Component{Button{Math::Geometry::Rectangle{Math::Geometry::Position{0.0f, 0.0f}, 160, 100},
									 [this]() {
										 environment.connect();
									 },
									 ButtonStyles{KShared::Colors::Presets::White,
												  KShared::Colors::Presets::DarkGray,
												  KShared::Colors::Presets::Gray},
									 "Connect",
									 KShared::Colors::Presets::Green,
									 24}});

				// Create creature button
				components.emplace(
					2,
					Component{
						Button{Math::Geometry::Rectangle{Math::Geometry::Position{0.0f, 0.0f}, 160, 100},
							   [this]() {
								   std::string       entered_name = get_component<TextInput>(4).extract_input();
								   const std::string selected_gender =
									   get_component<Opsiamethystos::Graphics::Panel::Components::LowLevel::DropBox>(5)
										   .extract_input();
								   const std::string selected_species =
									   get_component<Opsiamethystos::Graphics::Panel::Components::LowLevel::DropBox>(6)
										   .extract_input();


								   const auto x_text = get_component<TextInput>(8).extract_input();
								   const auto y_text = get_component<TextInput>(9).extract_input();


								   environment.throw_if_no_connected(
									   "To make a creature, the environment should be connected");

								   auto current_world = environment.take_current_world();
								   if (!current_world) {
									   throw std::runtime_error("No current world is selected");
								   }
								   const auto created = InputDispatcher::make_creature(environment,
																					   current_world->get(),
																					   selected_gender,
																					   selected_species,
																					   entered_name,
																					   x_text,
																					   y_text);
								   if (created) {
									   app_logger.log<LogLevel::Info>(std::format(
										   "Created creature: name={}, gender={}, species={}, position=({}, {})",
										   created->name,
										   magic_enum::enum_name(created->gender),
										   magic_enum::enum_name(created->specie),
										   created->position.x,
										   created->position.y));
								   } else {
									   app_logger.log<LogLevel::Info>("Could not create creature");
								   }
							   },
							   ButtonStyles{KShared::Colors::Presets::White,
											KShared::Colors::Presets::Gray,
											KShared::Colors::Presets::Purple},
							   "Make creature",
							   KShared::Colors::Presets::Gold,
							   24}});

				components.emplace(3,
								   Component{Opsiamethystos::Graphics::Panel::Components::Board{
									   Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, 300, 300}}});

				// Tick world button
				components.emplace(
					7,
					Component{Button{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, 160, 100},
									 [this]() {
										 environment.throw_if_no_connected(
											 "To tick the world, the environment should be connected");

										 auto current_world = environment.take_current_world();
										 if (!current_world) {
											 throw std::runtime_error("No current world is selected");
										 }
										 Commanders::World::tick_world(environment, current_world->get());
									 },
									 ButtonStyles{KShared::Colors::Presets::White,
												  KShared::Colors::Presets::Gray,
												  KShared::Colors::Presets::Purple},
									 "Tick world",
									 KShared::Colors::Presets::Gold,
									 24}});

				TextInput name_input{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, 180, 40},
									 KShared::Colors::Presets::White,
									 KShared::Colors::Presets::Black,
									 24,
									 Opsiamethystos::Drivers::Keyboard::raylib_source(),
									 Opsiamethystos::Drivers::Mouse::raylib_source()};
				name_input.set_placeholder("Name");
				components.emplace(4, Component{std::move(name_input)});

				TextInput x_input{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, 180, 40},
								  KShared::Colors::Presets::White,
								  KShared::Colors::Presets::Black,
								  24,
								  Opsiamethystos::Drivers::Keyboard::raylib_source(),
								  Opsiamethystos::Drivers::Mouse::raylib_source()};
				x_input.set_placeholder("X");
				components.emplace(8, Component{std::move(x_input)});

				TextInput y_input{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, 180, 40},
								  KShared::Colors::Presets::White,
								  KShared::Colors::Presets::Black,
								  24,
								  Opsiamethystos::Drivers::Keyboard::raylib_source(),
								  Opsiamethystos::Drivers::Mouse::raylib_source()};
				y_input.set_placeholder("Y");
				components.emplace(9, Component{std::move(y_input)});

				// Random maps to std::nullopt so the server chooses the creature's gender.
				components.emplace(5,
								   Component{Opsiamethystos::Graphics::Panel::Components::LowLevel::DropBox{
									   Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, 180, 140},
									   {"Male", "Female", "Random"},
									   0,
									   40,
									   24,
									   KShared::Colors::Presets::White,
									   KShared::Colors::Presets::Black,
									   KShared::Colors::Presets::Blue,
									   KShared::Colors::Presets::Red,
									   KShared::Colors::Presets::Green,
									   Opsiamethystos::Drivers::Mouse::raylib_source(),
									   Opsiamethystos::Drivers::Keyboard::raylib_source()}});

				// Random maps to std::nullopt so the server chooses the creature's species.
				components.emplace(6,
								   Component{Opsiamethystos::Graphics::Panel::Components::LowLevel::DropBox{
									   Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, 180, 120},
									   {"Crab", "Fish", "Crocodile", "Hippopotamus", "Random"},
									   0,
									   40,
									   24,
									   KShared::Colors::Presets::White,
									   KShared::Colors::Presets::Black,
									   KShared::Colors::Presets::Blue,
									   KShared::Colors::Presets::Red,
									   KShared::Colors::Presets::Green,
									   Opsiamethystos::Drivers::Mouse::raylib_source(),
									   Opsiamethystos::Drivers::Keyboard::raylib_source()}});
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

			MainTabViewer(WorldEnvironment &environment, Panel &panel)
				: environment(environment)
				, components(10)
				, panel(panel) {
				reserve_components();

				panel.add(components.share(0).value());
				panel.add(components.share(1).value());
				panel.add(components.share(2).value());
				panel.add(components.share(3).value());
				panel.add(components.share(4).value());
				panel.add(components.share(5).value());
				panel.add(components.share(6).value());
				panel.add(components.share(7).value());
				panel.add(components.share(8).value());
				panel.add(components.share(9).value());

				update_components();

				namespace Layout = Opsiamethystos::Graphics::Panel::Layout;
				namespace Font   = Opsiamethystos::Drivers::Font;

				// The status text switches between "Connected" and "Disconnected". Reserving the width of
				// the widest one keeps the slot stable, so the buttons next to it do not move.
				const auto status_width = Font::measure_text("Disconnected", 24).width;

				// Side-by-side identity controls keep both DropBoxes' expanded footprints reserved
				// while fitting the full view inside the panel's available height.
				const auto identity_controls = Layout::column(
					{Layout::content(Layout::row({Layout::content(components.share(4).value()),
												  Layout::content(components.share(5).value()),
												  Layout::content(components.share(6).value())},
												 {.spacing = 10, .cross_align = Layout::CrossAlign::START})),
					 Layout::content(Layout::row(
						 {Layout::content(components.share(8).value()), Layout::content(components.share(9).value())},
						 {.spacing = 10, .cross_align = Layout::CrossAlign::START}))},
					{.spacing = 10, .cross_align = Layout::CrossAlign::START});

				const auto connection_controls =
					Layout::row({Layout::content(components.share(0).value(), {.width = status_width, .height = 100}),
								 Layout::content(components.share(1).value())},
								{.spacing = 10, .cross_align = Layout::CrossAlign::START});

				// Reserving the left control width keeps connection state and its button on the right.
				const auto controls = Layout::row(
					{Layout::content(identity_controls, {.width = 850}), Layout::content(connection_controls)},
					{.spacing = 10, .cross_align = Layout::CrossAlign::START});

				// The symmetric padding gives the map a full-width row whose child is centered
				// without changing the board's own 300 by 300 size.
				const auto centered_map =
					Layout::row({Layout::content(components.share(3).value(), {.width = 300, .height = 300})},
								{.padding = {.left = 450, .right = 450}, .cross_align = Layout::CrossAlign::START});

				const auto action_buttons = Layout::row(
					{Layout::content(components.share(2).value()), Layout::content(components.share(7).value())},
					{.spacing = 10, .cross_align = Layout::CrossAlign::START});

				panel.set_layout(Layout::column(
					{Layout::content(controls), Layout::content(centered_map), Layout::content(action_buttons)},
					{.spacing = 10, .cross_align = Layout::CrossAlign::START}));
			}

			void run() {
				update_components();
			};

			Opsiamethystos::Graphics::Panel::Components::Board &get_board() {
				return get_component<Opsiamethystos::Graphics::Panel::Components::Board>(3);
			}
	};

	class CreaturesTabViewer {
		private:

			using Table = Opsiamethystos::Graphics::Panel::Components::MediumLevel::Table;

			std::shared_ptr<Component> table_component_;
			std::shared_ptr<Component> details_table_component_;
			std::shared_ptr<Component> id_input_component_;
			std::vector<Creature>      current_world_creatures_;

			void update_details(const std::string &entered_id) {
				auto  rows  = make_creature_details_rows(current_world_creatures_, entered_id);
				auto &table = std::get<Table>(details_table_component_->get_data());
				if (table.rows() != rows) {
					table.set_rows(std::move(rows));
				}
			}

		public:

			CreaturesTabViewer()
				: table_component_(
					  std::make_shared<Component>(Table{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F},
																				  Math::Geometry::Width{850},
																				  Math::Geometry::Height{700}},
														{"id", "gender", "species", "position", "name"},
														{},
														Math::Geometry::Height{36},
														GreaterThanZeroValue<int>{24}}))
				, details_table_component_(
					  std::make_shared<Component>(Table{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F},
																				  Math::Geometry::Width{530},
																				  Math::Geometry::Height{620}},
														{"Field", "Value"},
														{},
														Math::Geometry::Height{36},
														GreaterThanZeroValue<int>{24},
														KShared::Colors::Presets::Navy,
														KShared::Colors::Presets::White,
														KShared::Colors::Presets::Gray,
														KShared::Colors::Presets::Black,
														KShared::Colors::Presets::DarkGray,
														Opsiamethystos::Drivers::Mouse::raylib_source(),
														KShared::Colors::Presets::Blue,
														Opsiamethystos::Drivers::Keyboard::raylib_source(),
														{Math::Geometry::Width{190}, Math::Geometry::Width{340}}}))
				, id_input_component_(std::make_shared<Component>(
					  TextInput{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F},
														  Math::Geometry::Width{400},
														  Math::Geometry::Height{40}},
								KShared::Colors::Presets::White,
								KShared::Colors::Presets::Black,
								GreaterThanZeroValue<int>{24},
								Opsiamethystos::Drivers::Keyboard::raylib_source(),
								Opsiamethystos::Drivers::Mouse::raylib_source(),
								Opsiamethystos::Drivers::Font::measure_text,
								std::nullopt,
								"Creature's id",
								[this] {
									const auto &input = std::get<TextInput>(id_input_component_->get_data());
									update_details(input.get_text());
								}})) {}

			[[nodiscard]] Panel create_panel() const {
				Panel panel{Math::Geometry::Rectangle{Math::Geometry::Position{700, 500},
													  Math::Geometry::Width{1400},
													  Math::Geometry::Height{800}}};
				if (!panel.add(table_component_)) {
					throw std::runtime_error("Failed to add creatures table to its panel");
				}
				if (!panel.add(details_table_component_)) {
					throw std::runtime_error("Failed to add creature details table to its panel");
				}
				if (!panel.add(id_input_component_)) {
					throw std::runtime_error("Failed to add creature ID input to its panel");
				}

				namespace Layout = Opsiamethystos::Graphics::Panel::Layout;
				const auto lookup_panel =
					Layout::column({Layout::content(id_input_component_, {.width = 400, .height = 40}),
									Layout::content(details_table_component_, {.width = 530, .height = 620})},
								   {.spacing = 10, .cross_align = Layout::CrossAlign::START});
				panel.set_layout(Layout::row({Layout::content(lookup_panel, {.width = 530, .height = 700}),
											  Layout::content(table_component_, {.width = 850, .height = 700})},
											 {.spacing = 10, .cross_align = Layout::CrossAlign::START}));
				return panel;
			}

			void run(const std::vector<Creature> &creatures) {
				current_world_creatures_ = creatures;
				const auto &input        = std::get<TextInput>(id_input_component_->get_data());
				update_details(input.get_text());
				std::vector<std::vector<std::string>> rows;
				rows.reserve(current_world_creatures_.size());
				for (const auto &creature : current_world_creatures_) {
					rows.push_back({std::to_string(creature.id),
									std::string{magic_enum::enum_name(creature.gender)},
									std::string{magic_enum::enum_name(creature.specie)},
									std::format("({}, {})", creature.position.x, creature.position.y),
									creature.name});
				}

				auto &table = std::get<Table>(table_component_->get_data());
				if (table.rows() != rows) {
					table.set_rows(std::move(rows));
				}
			}
	};

	class Synchronizer {
		private:

			static constexpr std::size_t                 MAIN_TAB_INDEX      = 0;
			static constexpr std::size_t                 CREATURES_TAB_INDEX = 1;
			Opsiamethystos::Graphics::Panel::TabsManager tabs_manager{
				Panel{Math::Geometry::Rectangle{Math::Geometry::Position{700, 500},
												Math::Geometry::Width{1400},
												Math::Geometry::Height{800}}},
				Math::Geometry::Rectangle{Math::Geometry::Position{700, 50},
										  Math::Geometry::Width{1400},
										  Math::Geometry::Height{80}},
				"Main",
				ButtonStyles{KShared::Colors::Presets::White,
							 KShared::Colors::Presets::Blue,
							 KShared::Colors::Presets::Green},
				KShared::Colors::Presets::Black,
				GreaterThanZeroValue<int>{24},
				Math::Geometry::Thickness{2}};
			WorldEnvironment   environment;
			MainTabViewer      main_tab_viewer;
			CreaturesTabViewer creatures_tab_viewer;
			Graphics::Drawer   drawer;

		public:

			Synchronizer()
				: main_tab_viewer(environment, tabs_manager.get_current_panel())
				, drawer(300, 300, main_tab_viewer.get_board()) {
				tabs_manager.add(creatures_tab_viewer.create_panel(), "Creatures");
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
				const auto active_tab_index = tabs_manager.get_current_panel_index();
				if (active_tab_index == MAIN_TAB_INDEX) {
					main_tab_viewer.run();
					if (const auto world = environment.take_current_world()) {
						drawer.draw(world->get());
					}
				} else if (active_tab_index == CREATURES_TAB_INDEX) {
					if (const auto world = environment.take_current_world()) {
						creatures_tab_viewer.run(world->get().get_creatures());
					} else {
						creatures_tab_viewer.run({});
					}
				}

				const auto layout = tabs_manager.update();
				if (!layout) {
					throw std::runtime_error(
						std::string{Opsiamethystos::Graphics::Panel::to_string(layout.error().code)});
				}
				assert(!layout->overflowed);

				tabs_manager.draw();
			}
	};
} // namespace KApp
