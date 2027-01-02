#include "app/tabs/creatures/creatures_tab_viewer.hpp"

#include "app/tabs/creatures/creature_details.hpp"
#include "app/tabs/utility.hpp"
#include "app/theme.hpp"
#include "opsiamethystos/drivers/font.hpp"
#include "opsiamethystos/drivers/keyboard.hpp"
#include "opsiamethystos/drivers/mouse.hpp"
#include "opsiamethystos/graphics/panel/components/board.hpp"
#include "opsiamethystos/graphics/panel/components/component.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/text_input.hpp"
#include "opsiamethystos/graphics/panel/components/medium_level/table.hpp"
#include "opsiamethystos/graphics/panel/layout/layout.hpp"

#include <format>
#include <magic_enum/magic_enum.hpp>
#include <optional>
#include <utility>

namespace KApp::Tabs::Creatures {

	void CreaturesTabViewer::update_details(const std::string &entered_id) {
		using Board = Opsiamethystos::Graphics::Panel::Components::Board;
		using Table = Opsiamethystos::Graphics::Panel::Components::MediumLevel::Table;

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
				float           scale = Graphics::creature_sprite_scale(*it->second, preview_extent, preview_extent);
				if (creature->specie == Karkinolution::Organisms::Entities::Creature::CreatureSpecies::CROCODILE) {
					// The crocodile sprite needs extra size in the details preview only.
					scale *= 1.49F;
				}
				sprite_board.draw_texture(it->second, board_bounds.position, GreaterThanZeroValue<float>{scale});
			}
		}
	}

	std::shared_ptr<Component> CreaturesTabViewer::make_table(const float                        width,
															  const float                        height,
															  std::vector<std::string>           headers,
															  std::vector<Math::Geometry::Width> column_widths) {
		using Table = Opsiamethystos::Graphics::Panel::Components::MediumLevel::Table;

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

	CreaturesTabViewer::CreaturesTabViewer()
		: sprite_board_component_(std::make_shared<Component>(Opsiamethystos::Graphics::Panel::Components::Board{
			  Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F},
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
		, details_table_component_(
			  make_table(530.0F, 480.0F, {"Field", "Value"}, {Math::Geometry::Width{190}, Math::Geometry::Width{340}}))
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

	Panel CreaturesTabViewer::create_panel() const {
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

	void CreaturesTabViewer::run(const std::vector<Creature> &creatures) {
		using Table = Opsiamethystos::Graphics::Panel::Components::MediumLevel::Table;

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

} // namespace KApp::Tabs::Creatures
