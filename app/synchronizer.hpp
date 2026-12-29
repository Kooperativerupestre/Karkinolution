#pragma once

#include "app/aliases.hpp"
#include "app/commanders/concepts.hpp"
#include "app/graphics/drawer.hpp"
#include "app/input_dispatcher.hpp"
#include "app/logger.hpp"
#include "app/theme.hpp"
#include "opsiamethystos/drivers/font.hpp"
#include "opsiamethystos/drivers/font_manager.hpp"
#include "opsiamethystos/graphics/panel/components/board.hpp"
#include "opsiamethystos/graphics/panel/components/component.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/button.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/drop_box.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/rectangle.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/text_input.hpp"
#include "opsiamethystos/graphics/panel/components/medium_level/console.hpp"
#include "opsiamethystos/graphics/panel/components/medium_level/table.hpp"
#include "opsiamethystos/graphics/panel/layout/layout.hpp"
#include "opsiamethystos/graphics/panel/tabs_manager.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"
#include "shared/core/color.hpp"
#include "shared/functional/optional_reference.hpp"

#include <algorithm>
#include <app/commanders/creature.hpp>
#include <app/commanders/world.hpp>
#include <app/creature_details.hpp>
#include <app/event_formatter.hpp>
#include <app/world_environment.hpp>
#include <cassert>
#include <chrono>
#include <cmath>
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
#include <unordered_map>
#include <utility>
#include <vector>

namespace KApp {

	inline void add_to_panel(Panel                            &panel,
							 const std::shared_ptr<Component> &component,
							 const char*                       component_name,
							 const char*                       panel_name) {
		if (!panel.add(component)) {
			throw std::runtime_error(std::format("Failed to add {} to {} panel", component_name, panel_name));
		}
	}

	class MainTabViewer {
		private:

			using Console   = Opsiamethystos::Graphics::Panel::Components::MediumLevel::Console;
			using Rectangle = Opsiamethystos::Graphics::Panel::Components::LowLevel::Rectangle;

			static constexpr std::size_t               EVENT_BATCH_LIMIT  = 200;
			static constexpr std::chrono::milliseconds EVENT_WAIT_TIMEOUT = std::chrono::milliseconds{75};
			static constexpr std::chrono::milliseconds TICK_INTERVAL      = std::chrono::milliseconds{700};
			static constexpr float                     CONSOLE_WIDTH      = 400.0F;
			static constexpr float                     CONSOLE_BORDER     = 2.0F;
			static constexpr float                     CONSOLE_TITLE_H    = 36.0F;
			static constexpr float                     CONSOLE_BODY_H     = 440.0F;
			static constexpr float                     STATS_WIDTH        = 140.0F;
			static constexpr float                     STATS_LINE_HEIGHT  = 30.0F;
			static constexpr float                     ACTION_HEIGHT      = 100.0F;
			static constexpr float                     MAP_AREA_RATIO     = 0.7F;
			static constexpr float                     PANEL_HEIGHT       = 800.0F;
			static constexpr float                     STATUS_HEIGHT      = 40.0F;
			static constexpr float                     HEADER_SPACING     = 10.0F;
			static constexpr float                     MAP_STACK_SPACING  = 8.0F;

			WorldEnvironment &environment;

			const Opsiamethystos::Drivers::Font::FontsManager &fonts_manager_;
			Opsiamethystos::Drivers::Font::FontId              font_id_;

			ComponentsStorage components;

			Panel                                &panel;
			std::size_t                           ticks_count_{};
			std::size_t                           deaths_count_{};
			bool                                  paused_{};
			std::chrono::steady_clock::time_point next_tick_at_ = std::chrono::steady_clock::now() + TICK_INTERVAL;

			void toggle_ticks() {
				paused_ = !paused_;
				get_component<Button>(2).set_text(paused_ ? ">" : "||");
				if (!paused_) {
					next_tick_at_ = std::chrono::steady_clock::now() + TICK_INTERVAL;
				}
			}

			void tick_if_due() {
				if (paused_) {
					return;
				}

				const auto now = std::chrono::steady_clock::now();
				if (now < next_tick_at_) {
					return;
				}

				tick_and_collect_events();
				next_tick_at_ = std::chrono::steady_clock::now() + TICK_INTERVAL;
			}

			void tick_and_collect_events() {
				environment.throw_if_no_connected("To tick the world, the environment should be connected");

				auto current_world = environment.take_current_world();
				if (!current_world) {
					throw std::runtime_error("No current world is selected");
				}

				// Snapshot names before ticking because sync() removes creatures that die on this tick.
				std::unordered_map<OrganismId, std::string> creature_names;
				for (const auto &creature : current_world->get().get_creatures()) {
					if (!creature.name.empty()) {
						creature_names.emplace(creature.id, creature.name);
					}
				}

				Commanders::World::tick_world(environment, current_world->get());

				const auto events  = environment.pop_n_for(EVENT_BATCH_LIMIT, EVENT_WAIT_TIMEOUT);
				auto      &console = get_console();
				for (const auto &event : events) {
					if (event.kind_is(Karkinolution::World::Events::Kind::DEATH)) {
						++deaths_count_;
					}
					console.append_line(format_event(event, creature_names));
				}
				++ticks_count_;
				update_statistics(current_world->get());
			}

			void update_statistics(const World &world) {
				get_component<Label>(9).set_text(std::format("World ticks: {}", ticks_count_));
				get_component<Label>(10).set_text(std::format("Creatures: {}", world.get_creatures().size()));
				get_component<Label>(11).set_text(std::format("Bodies: {}", world.get_corpses().size()));
				get_component<Label>(12).set_text(std::format("Deaths: {}", deaths_count_));
			}

			void reserve_components() {
				// Connection status label -> Label
				components.emplace(
					0,
					Component{
						Label{Math::Geometry::Rectangle{Math::Geometry::Position{0.0f, 0.0f}, 160.0F, STATUS_HEIGHT},
							  "Disconnected",
							  Theme::surface,
							  Theme::status_disconnected,
							  24}});

				components.emplace(1,
								   Component{Opsiamethystos::Graphics::Panel::Components::Board{
									   Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, 480, 480}}});

				// The pause/play glyph reflects whether automatic world ticks are enabled.
				components.emplace(
					2,
					Component{Button{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, 160, 100},
									 [this]() {
										 toggle_ticks();
									 },
									 Theme::button_styles(),
									 "||",
									 Theme::text_primary,
									 24}});

				components.emplace(
					9,
					Component{Label{
						Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, STATS_WIDTH, STATS_LINE_HEIGHT},
						"World ticks: 0",
						Theme::surface,
						Theme::text_primary,
						24}});
				components.emplace(
					10,
					Component{Label{
						Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, STATS_WIDTH, STATS_LINE_HEIGHT},
						"Creatures: 0",
						Theme::surface,
						Theme::text_primary,
						24}});
				components.emplace(
					11,
					Component{Label{
						Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, STATS_WIDTH, STATS_LINE_HEIGHT},
						"Bodies: 0",
						Theme::surface,
						Theme::text_primary,
						24}});
				components.emplace(
					12,
					Component{Label{
						Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, STATS_WIDTH, STATS_LINE_HEIGHT},
						"Deaths: 0",
						Theme::surface,
						Theme::text_primary,
						24}});

				// Events console
				components.emplace(3,
								   Component{Console{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F},
																			   CONSOLE_WIDTH - 2.0F * CONSOLE_BORDER,
																			   CONSOLE_BODY_H},
													 fonts_manager_,
													 Console::Style{.font           = font_id_,
																	.font_size      = 24,
																	.letter_spacing = std::nullopt,
																	.line_spacing   = 4.0F,
																	.color          = Theme::text_primary}}});

				// Events console title & border frame
				components.emplace(
					4,
					Component{Label{
						Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, CONSOLE_WIDTH, CONSOLE_TITLE_H},
						"Events",
						Theme::table_header,
						Theme::text_primary,
						24}});

				components.emplace(
					5,
					Component{Rectangle{
						Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, CONSOLE_WIDTH, CONSOLE_BORDER},
						Theme::border}});
				components.emplace(
					6,
					Component{Rectangle{
						Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, CONSOLE_WIDTH, CONSOLE_BORDER},
						Theme::border}});
				components.emplace(
					7,
					Component{Rectangle{
						Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, CONSOLE_BORDER, CONSOLE_BODY_H},
						Theme::border}});
				components.emplace(
					8,
					Component{Rectangle{
						Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, CONSOLE_BORDER, CONSOLE_BODY_H},
						Theme::border}});
			}

			template <typename T> T &get_component(std::size_t index) {
				return std::get<T>(components.share(index).value()->get_data());
			}

			Console &get_console() {
				return get_component<Console>(3);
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

			MainTabViewer(WorldEnvironment                                  &environment,
						  Panel                                             &panel,
						  const Opsiamethystos::Drivers::Font::FontsManager &fonts_manager,
						  Opsiamethystos::Drivers::Font::FontId              font_id)
				: environment(environment)
				, fonts_manager_(fonts_manager)
				, font_id_(font_id)
				, components(13)
				, panel(panel) {
				reserve_components();

				for (std::size_t i = 0; i < 13; ++i) {
					panel.add(components.share(i).value());
				}

				update_components();

				namespace Layout = Opsiamethystos::Graphics::Panel::Layout;
				namespace Font   = Opsiamethystos::Drivers::Font;

				// The status text switches between "Connected" and "Disconnected". Reserving the width of
				// the widest one keeps the slot stable.
				const auto status_width = Font::measure_text("Disconnected", 24).width;

				const auto status_label =
					Layout::content(components.share(0).value(), {.width = status_width, .height = STATUS_HEIGHT});

				// Right-aligning the status label with right padding keeps it in the top-right corner
				// without pressing against the window edge.
				const auto controls =
					Layout::column({status_label}, {.padding = {.right = 30}, .cross_align = Layout::CrossAlign::END});

				// Frame the events console with a "Events" header and a 2px border box (400x480 total).
				const auto console_middle = Layout::row(
					{Layout::content(components.share(7).value(), {.width = CONSOLE_BORDER, .height = CONSOLE_BODY_H}),
					 Layout::content(components.share(3).value(),
									 {.width = CONSOLE_WIDTH - 2.0F * CONSOLE_BORDER, .height = CONSOLE_BODY_H}),
					 Layout::content(components.share(8).value(), {.width = CONSOLE_BORDER, .height = CONSOLE_BODY_H})},
					{.cross_align = Layout::CrossAlign::CENTER});

				const auto events_panel = Layout::column(
					{Layout::content(components.share(4).value(), {.width = CONSOLE_WIDTH, .height = CONSOLE_TITLE_H}),
					 Layout::content(components.share(5).value(), {.width = CONSOLE_WIDTH, .height = CONSOLE_BORDER}),
					 Layout::content(console_middle),
					 Layout::content(components.share(6).value(), {.width = CONSOLE_WIDTH, .height = CONSOLE_BORDER})},
					{.cross_align = Layout::CrossAlign::END});

				const float target_map_extent    = std::sqrt(1400.0F * 800.0F * MAP_AREA_RATIO);
				const float available_map_extent = PANEL_HEIGHT - STATUS_HEIGHT - HEADER_SPACING - STATS_LINE_HEIGHT
					- ACTION_HEIGHT - 2.0F * MAP_STACK_SPACING;
				const float map_extent     = std::min(target_map_extent, available_map_extent);
				const auto  statistics_row = Layout::row(
                    {Layout::content(components.share(9).value(), {.width = STATS_WIDTH, .height = STATS_LINE_HEIGHT}),
					  Layout::content(components.share(10).value(), {.width = STATS_WIDTH, .height = STATS_LINE_HEIGHT}),
					  Layout::content(components.share(11).value(), {.width = STATS_WIDTH, .height = STATS_LINE_HEIGHT}),
					  Layout::content(components.share(12).value(),
									  {.width = STATS_WIDTH, .height = STATS_LINE_HEIGHT})},
                    {.spacing = 10.0F, .cross_align = Layout::CrossAlign::CENTER});
				const auto map_column =
					Layout::column({Layout::content(statistics_row),
									Layout::content(Layout::leaf(components.share(1).value(),
																 {.width = map_extent, .height = map_extent})),
									Layout::content(Layout::column({Layout::content(components.share(2).value())},
																   {.cross_align = Layout::CrossAlign::CENTER}),
													{.width = map_extent, .height = ACTION_HEIGHT})},
								   {.spacing = MAP_STACK_SPACING, .cross_align = Layout::CrossAlign::START});

				const auto main_area = Layout::row(
					{Layout::content(map_column), Layout::fill(events_panel)},
					{.padding = {.left = 40, .right = 30}, .spacing = 30, .cross_align = Layout::CrossAlign::CENTER});

				panel.set_layout(
					Layout::column({Layout::content(controls), Layout::content(main_area)},
								   {.spacing = HEADER_SPACING, .cross_align = Layout::CrossAlign::STRETCH}));
			}

			void run() {
				update_components();
				if (const auto current_world = environment.take_current_world()) {
					update_statistics(current_world->get());
				}
			};

			void run_scheduled_tick() {
				tick_if_due();
			}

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

			static std::shared_ptr<Component> make_drop_box(const float height, std::vector<std::string> options) {
				return std::make_shared<Component>(
					DropBox{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, 180.0F, height},
							std::move(options),
							0,
							40,
							24,
							Theme::surface_recessed,
							Theme::text_primary,
							Theme::selection_bg,
							Theme::surface_hover,
							Theme::scrollbar,
							Opsiamethystos::Drivers::Mouse::raylib_source(),
							Opsiamethystos::Drivers::Keyboard::raylib_source()});
			}

			void create_creature_from_inputs() {
				std::string       entered_name = std::get<TextInput>(name_input_component_->get_data()).extract_input();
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
			}

		public:

			explicit CreatingTabViewer(WorldEnvironment &environment)
				: environment_(environment)
				, name_input_component_(make_text_input("Name"))
				// Random maps to std::nullopt so the server chooses the creature's gender.
				, gender_box_component_(make_drop_box(200.0F, {"Male", "Female", "Random"}))
				// Random maps to std::nullopt so the server chooses the creature's species.
				, species_box_component_(make_drop_box(260.0F, {"Crab", "Fish", "Crocodile", "Hippopotamus", "Random"}))
				, x_input_component_(make_text_input("X"))
				, y_input_component_(make_text_input("Y"))
				, make_creature_button_component_(std::make_shared<Component>(
					  Button{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, 160, 100},
							 [this]() {
								 create_creature_from_inputs();
							 },
							 Theme::button_styles(),
							 "Make creature",
							 Theme::text_primary,
							 24})) {}

			[[nodiscard]] Panel create_panel() const {
				Panel panel{Math::Geometry::Rectangle{Math::Geometry::Position{700, 500},
													  Math::Geometry::Width{1400},
													  Math::Geometry::Height{800}}};
				add_to_panel(panel, name_input_component_, "creature name input", "Creating");
				add_to_panel(panel, gender_box_component_, "gender dropbox", "Creating");
				add_to_panel(panel, species_box_component_, "species dropbox", "Creating");
				add_to_panel(panel, x_input_component_, "x coordinate input", "Creating");
				add_to_panel(panel, y_input_component_, "y coordinate input", "Creating");
				add_to_panel(panel, make_creature_button_component_, "make creature button", "Creating");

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
						float scale = Graphics::creature_sprite_scale(*it->second, preview_extent, preview_extent);
						if (creature->specie
							== Karkinolution::Organisms::Entities::Creature::CreatureSpecies::CROCODILE) {
							// The crocodile sprite needs extra size in the details preview only.
							scale *= 1.49F;
						}
						sprite_board.draw_texture(it->second,
												  board_bounds.position,
												  GreaterThanZeroValue<float>{scale});
					}
				}
			}

			static std::shared_ptr<Component> make_table(const float                        width,
														 const float                        height,
														 std::vector<std::string>           headers,
														 std::vector<Math::Geometry::Width> column_widths) {
				return std::make_shared<Component>(Table{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F},
																				   Math::Geometry::Width{width},
																				   Math::Geometry::Height{height}},
														 std::move(headers),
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
														 std::move(column_widths)});
			}

		public:

			CreaturesTabViewer()
				: sprite_board_component_(
					  std::make_shared<Component>(Board{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F},
																				  Math::Geometry::Width{530},
																				  Math::Geometry::Height{150}}}))
				, table_component_(make_table(820.0F,
											  700.0F,
											  {"id", "gender", "species", "position", "name"},
											  {Math::Geometry::Width{80},
											   Math::Geometry::Width{120},
											   Math::Geometry::Width{170},
											   Math::Geometry::Width{180},
											   Math::Geometry::Width{250}}))
				, details_table_component_(make_table(530.0F,
													  480.0F,
													  {"Field", "Value"},
													  {Math::Geometry::Width{190}, Math::Geometry::Width{340}}))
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
				add_to_panel(panel, sprite_board_component_, "creature sprite board", "Creatures");
				add_to_panel(panel, table_component_, "creatures table", "Creatures");
				add_to_panel(panel, details_table_component_, "creature details table", "Creatures");
				add_to_panel(panel, id_input_component_, "creature ID input", "Creatures");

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

			Synchronizer(const Opsiamethystos::Drivers::Font::FontsManager &fonts_manager,
						 Opsiamethystos::Drivers::Font::FontId              font_id)
				: main_tab_viewer(environment, tabs_manager.get_current_panel(), fonts_manager, font_id)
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
				main_tab_viewer.run_scheduled_tick();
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
