#pragma once

#include "app/aliases.hpp"
#include "app/commanders/concepts.hpp"
#include "app/graphics/drawer.hpp"
#include "app/input_dispatcher.hpp"
#include "app/logger.hpp"
#include "app/theme.hpp"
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

			WorldEnvironment &environment;

			ComponentsStorage components;

			Panel &panel;

			void reserve_components() {
				// Connection status label -> Label
				components.emplace(
					0,
					Component{Label{Math::Geometry::Rectangle{Math::Geometry::Position{0.0f, 0.0f}, 160, 160},
									"Disconnected",
									Theme::surface,
									Theme::status_disconnected,
									24}});

				components.emplace(1,
								   Component{Opsiamethystos::Graphics::Panel::Components::Board{
									   Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, 480, 480}}});

				// Tick world button
				components.emplace(
					2,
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
									 Theme::button_styles(),
									 "Tick world",
									 Theme::text_primary,
									 24}});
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
						status.set_text_color(Theme::status_connected);
					} else {
						status.set_text("Disconnected");
						status.set_text_color(Theme::status_disconnected);
					}
				}
			}

		public:

			MainTabViewer(WorldEnvironment &environment, Panel &panel)
				: environment(environment)
				, components(3)
				, panel(panel) {
				reserve_components();

				panel.add(components.share(0).value());
				panel.add(components.share(1).value());
				panel.add(components.share(2).value());

				update_components();

				namespace Layout = Opsiamethystos::Graphics::Panel::Layout;
				namespace Font   = Opsiamethystos::Drivers::Font;

				// The status text switches between "Connected" and "Disconnected". Reserving the width of
				// the widest one keeps the slot stable.
				const auto status_width = Font::measure_text("Disconnected", 24).width;

				const auto status_label =
					Layout::content(components.share(0).value(), {.width = status_width, .height = 100});

				// Right-aligning the status label with right padding keeps it in the top-right corner
				// without pressing against the window edge.
				const auto controls =
					Layout::column({status_label}, {.padding = {.right = 30}, .cross_align = Layout::CrossAlign::END});

				// Keep the 480x480 map centered horizontally (left edge at 460 in 1400px) while placing
				// Tick world vertically centered on the left with 40px left padding.
				const auto main_area =
					Layout::row({Layout::content(components.share(2).value()),
								 Layout::content(components.share(1).value(), {.width = 480, .height = 480})},
								{.padding = {.left = 40}, .spacing = 260, .cross_align = Layout::CrossAlign::CENTER});

				panel.set_layout(Layout::column({Layout::content(controls), Layout::content(main_area)},
												{.spacing = 10, .cross_align = Layout::CrossAlign::STRETCH}));
			}

			void run() {
				update_components();
			};

			Opsiamethystos::Graphics::Panel::Components::Board &get_board() {
				return get_component<Opsiamethystos::Graphics::Panel::Components::Board>(1);
			}
	};

	class CreatingTabViewer {
		private:

			using DropBox = Opsiamethystos::Graphics::Panel::Components::LowLevel::DropBox;

			WorldEnvironment          &environment_;
			std::shared_ptr<Component> name_input_component_;
			std::shared_ptr<Component> gender_box_component_;
			std::shared_ptr<Component> species_box_component_;
			std::shared_ptr<Component> x_input_component_;
			std::shared_ptr<Component> y_input_component_;
			std::shared_ptr<Component> make_creature_button_component_;

			static std::shared_ptr<Component> make_text_input(std::string placeholder) {
				TextInput input{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, 180, 40},
								Theme::surface_recessed,
								Theme::text_primary,
								24,
								Opsiamethystos::Drivers::Keyboard::raylib_source(),
								Opsiamethystos::Drivers::Mouse::raylib_source()};
				input.set_placeholder(std::move(placeholder));
				return std::make_shared<Component>(std::move(input));
			}

		public:

			explicit CreatingTabViewer(WorldEnvironment &environment)
				: environment_(environment)
				, name_input_component_(make_text_input("Name"))
				// Random maps to std::nullopt so the server chooses the creature's gender.
				, gender_box_component_(std::make_shared<Component>(
					  DropBox{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, 180, 200},
							  {"Male", "Female", "Random"},
							  0,
							  40,
							  24,
							  Theme::surface_recessed,
							  Theme::text_primary,
							  Theme::selection_bg,
							  Theme::surface_hover,
							  Theme::scrollbar,
							  Opsiamethystos::Drivers::Mouse::raylib_source(),
							  Opsiamethystos::Drivers::Keyboard::raylib_source()}))
				// Random maps to std::nullopt so the server chooses the creature's species.
				, species_box_component_(std::make_shared<Component>(
					  DropBox{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, 180, 260},
							  {"Crab", "Fish", "Crocodile", "Hippopotamus", "Random"},
							  0,
							  40,
							  24,
							  Theme::surface_recessed,
							  Theme::text_primary,
							  Theme::selection_bg,
							  Theme::surface_hover,
							  Theme::scrollbar,
							  Opsiamethystos::Drivers::Mouse::raylib_source(),
							  Opsiamethystos::Drivers::Keyboard::raylib_source()}))
				, x_input_component_(make_text_input("X"))
				, y_input_component_(make_text_input("Y"))
				, make_creature_button_component_(std::make_shared<Component>(Button{
					  Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, 160, 100},
					  [this]() {
						  std::string entered_name =
							  std::get<TextInput>(name_input_component_->get_data()).extract_input();
						  const std::string selected_gender =
							  std::get<DropBox>(gender_box_component_->get_data()).extract_input();
						  const std::string selected_species =
							  std::get<DropBox>(species_box_component_->get_data()).extract_input();
						  const auto x_text = std::get<TextInput>(x_input_component_->get_data()).extract_input();
						  const auto y_text = std::get<TextInput>(y_input_component_->get_data()).extract_input();

						  environment_.throw_if_no_connected("To make a creature, the environment should be connected");

						  auto current_world = environment_.take_current_world();
						  if (!current_world) {
							  throw std::runtime_error("No current world is selected");
						  }
						  const auto created = InputDispatcher::make_creature(environment_,
																			  current_world->get(),
																			  selected_gender,
																			  selected_species,
																			  entered_name,
																			  x_text,
																			  y_text);
						  if (created) {
							  app_logger.log<LogLevel::Info>(
								  std::format("Created creature: name={}, gender={}, species={}, position=({}, {})",
											  created->name,
											  magic_enum::enum_name(created->gender),
											  magic_enum::enum_name(created->specie),
											  created->position.x,
											  created->position.y));
						  } else {
							  app_logger.log<LogLevel::Info>("Could not create creature");
						  }
					  },
					  Theme::button_styles(),
					  "Make creature",
					  Theme::text_primary,
					  24})) {}

			[[nodiscard]] Panel create_panel() const {
				Panel      panel{Math::Geometry::Rectangle{Math::Geometry::Position{700, 500},
                                                      Math::Geometry::Width{1400},
                                                      Math::Geometry::Height{800}}};
				const auto add_or_throw = [&panel](const std::shared_ptr<Component> &component, const char* name) {
					if (!panel.add(component)) {
						throw std::runtime_error(std::format("Failed to add {} to Creating panel", name));
					}
				};
				add_or_throw(name_input_component_, "creature name input");
				add_or_throw(gender_box_component_, "gender dropbox");
				add_or_throw(species_box_component_, "species dropbox");
				add_or_throw(x_input_component_, "x coordinate input");
				add_or_throw(y_input_component_, "y coordinate input");
				add_or_throw(make_creature_button_component_, "make creature button");

				namespace Layout = Opsiamethystos::Graphics::Panel::Layout;

				// Side-by-side identity controls keep both DropBoxes' expanded footprints reserved.
				const auto identity_row = Layout::row({Layout::content(name_input_component_),
													   Layout::content(gender_box_component_),
													   Layout::content(species_box_component_)},
													  {.spacing = 10, .cross_align = Layout::CrossAlign::START});

				const auto position_row =
					Layout::row({Layout::content(x_input_component_), Layout::content(y_input_component_)},
								{.spacing = 10, .cross_align = Layout::CrossAlign::START});

				panel.set_layout(Layout::column(
					{Layout::content(identity_row),
					 Layout::content(position_row),
					 Layout::content(make_creature_button_component_)},
					{.padding = {.left = 20, .top = 20}, .spacing = 10, .cross_align = Layout::CrossAlign::START}));
				return panel;
			}
	};

	class CreaturesTabViewer {
		private:

			using Board = Opsiamethystos::Graphics::Panel::Components::Board;
			using Table = Opsiamethystos::Graphics::Panel::Components::MediumLevel::Table;

			std::shared_ptr<Component>  sprite_board_component_;
			std::shared_ptr<Component>  table_component_;
			std::shared_ptr<Component>  details_table_component_;
			std::shared_ptr<Component>  id_input_component_;
			Graphics::CreatureSpriteMap creature_sprites_;
			std::vector<Creature>       current_world_creatures_;

			void update_details(const std::string &entered_id) {
				auto  rows  = make_creature_details_rows(current_world_creatures_, entered_id);
				auto &table = std::get<Table>(details_table_component_->get_data());
				if (table.rows() != rows) {
					table.set_rows(std::move(rows));
				}

				auto &sprite_board = std::get<Board>(sprite_board_component_->get_data());
				sprite_board.clear();
				const auto board_bounds = sprite_board.get_bounds();
				sprite_board.draw_rectangle(board_bounds, Theme::surface_recessed);
				if (const auto* creature = find_creature_by_id(current_world_creatures_, entered_id)) {
					if (const auto it = creature_sprites_.find(creature->specie);
						it != creature_sprites_.end() && it->second->get_width() > 0 && it->second->get_height() > 0) {
						constexpr float preview_extent = 130.0F;
						const float     scale          = Graphics::creature_sprite_scale(creature->specie,
                                                                            *it->second,
                                                                            preview_extent,
                                                                            preview_extent);
						sprite_board.draw_texture(it->second,
												  board_bounds.position,
												  GreaterThanZeroValue<float>{scale});
					}
				}
			}

		public:

			CreaturesTabViewer()
				: sprite_board_component_(
					  std::make_shared<Component>(Board{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F},
																				  Math::Geometry::Width{530},
																				  Math::Geometry::Height{150}}}))
				, table_component_(
					  std::make_shared<Component>(Table{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F},
																				  Math::Geometry::Width{820},
																				  Math::Geometry::Height{700}},
														{"id", "gender", "species", "position", "name"},
														{},
														Math::Geometry::Height{36},
														GreaterThanZeroValue<int>{24},
														Theme::table_header,
														Theme::surface_recessed,
														Theme::border,
														Theme::text_primary,
														Theme::scrollbar,
														Opsiamethystos::Drivers::Mouse::raylib_source(),
														Theme::selection_bg,
														Opsiamethystos::Drivers::Keyboard::raylib_source(),
														{Math::Geometry::Width{80},
														 Math::Geometry::Width{120},
														 Math::Geometry::Width{170},
														 Math::Geometry::Width{180},
														 Math::Geometry::Width{250}}}))
				, details_table_component_(
					  std::make_shared<Component>(Table{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F},
																				  Math::Geometry::Width{530},
																				  Math::Geometry::Height{480}},
														{"Field", "Value"},
														{},
														Math::Geometry::Height{36},
														GreaterThanZeroValue<int>{24},
														Theme::table_header,
														Theme::surface_recessed,
														Theme::border,
														Theme::text_primary,
														Theme::scrollbar,
														Opsiamethystos::Drivers::Mouse::raylib_source(),
														Theme::selection_bg,
														Opsiamethystos::Drivers::Keyboard::raylib_source(),
														{Math::Geometry::Width{190}, Math::Geometry::Width{340}}}))
				, id_input_component_(std::make_shared<Component>(
					  TextInput{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F},
														  Math::Geometry::Width{400},
														  Math::Geometry::Height{40}},
								Theme::surface_recessed,
								Theme::text_primary,
								GreaterThanZeroValue<int>{24},
								Opsiamethystos::Drivers::Keyboard::raylib_source(),
								Opsiamethystos::Drivers::Mouse::raylib_source(),
								Opsiamethystos::Drivers::Font::measure_text,
								std::nullopt,
								"Creature's id",
								[this] {
									const auto &input = std::get<TextInput>(id_input_component_->get_data());
									update_details(input.get_text());
								}}))
				, creature_sprites_(Graphics::load_creature_sprites()) {}

			[[nodiscard]] Panel create_panel() const {
				Panel panel{Math::Geometry::Rectangle{Math::Geometry::Position{700, 500},
													  Math::Geometry::Width{1400},
													  Math::Geometry::Height{800}}};
				if (!panel.add(sprite_board_component_)) {
					throw std::runtime_error("Failed to add creature sprite board to its panel");
				}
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
					Layout::column({Layout::content(sprite_board_component_, {.width = 530, .height = 150}),
									Layout::content(id_input_component_, {.width = 400, .height = 40}),
									Layout::content(details_table_component_, {.width = 530, .height = 480})},
								   {.spacing = 10, .cross_align = Layout::CrossAlign::START});
				panel.set_layout(Layout::row(
					{Layout::content(lookup_panel, {.width = 530, .height = 700}),
					 Layout::content(table_component_, {.width = 820, .height = 700})},
					{.padding = {.left = 20, .right = 20}, .spacing = 10, .cross_align = Layout::CrossAlign::START}));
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
			static constexpr std::size_t                 CREATING_TAB_INDEX  = 2;
			Opsiamethystos::Graphics::Panel::TabsManager tabs_manager{
				Panel{Math::Geometry::Rectangle{Math::Geometry::Position{700, 500},
												Math::Geometry::Width{1400},
												Math::Geometry::Height{800}}},
				Math::Geometry::Rectangle{Math::Geometry::Position{700, 50},
										  Math::Geometry::Width{1400},
										  Math::Geometry::Height{80}},
				"Main",
				Theme::tab_styles(),
				Theme::text_primary,
				GreaterThanZeroValue<int>{24},
				Math::Geometry::Thickness{2}};
			WorldEnvironment   environment;
			MainTabViewer      main_tab_viewer;
			CreaturesTabViewer creatures_tab_viewer;
			CreatingTabViewer  creating_tab_viewer;
			Graphics::Drawer   drawer;

		public:

			Synchronizer()
				: main_tab_viewer(environment, tabs_manager.get_current_panel())
				, creating_tab_viewer(environment)
				, drawer(480, 480, main_tab_viewer.get_board()) {
				tabs_manager.add(creatures_tab_viewer.create_panel(), "Creatures");
				tabs_manager.add(creating_tab_viewer.create_panel(), "Creating");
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
