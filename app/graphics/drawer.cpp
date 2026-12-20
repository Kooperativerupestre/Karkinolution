#include "app/theme.hpp"
#include "karkinolution/terrain/soil/soil.hpp"
#include "shared/core/color.hpp"

#include <algorithm>
#include <app/graphics/drawer.hpp>
#include <array>
#include <cmath>
#include <iomanip>
#include <limits>
#include <opsiamethystos/drivers/application_directory.hpp>
#include <opsiamethystos/drivers/font.hpp>
#include <sstream>
#include <string>
#include <utility>

namespace KApp::Graphics {
	namespace {
		inline constexpr float CREATURE_VISUAL_SCALE_FACTOR = 75.0F;
		inline constexpr float MAP_MARGIN_RATIO             = 0.1F;
		inline constexpr float ARROW_HEAD_LENGTH_RATIO      = 0.25F;
		inline constexpr float ARROW_HEAD_HALF_WIDTH_RATIO  = 0.125F;
		inline constexpr float ARROW_THICKNESS_RATIO        = 0.01F;
		inline constexpr float LINE_THICKNESS_MULTIPLIER    = 14.0F;
		inline constexpr float LINE_EDGE_INSET_RATIO        = 1.0F;
		// Match the 24px font atlas loaded by KApp so coordinate labels render 1:1 without upscaling.
		inline constexpr int   LABEL_FONT_SIZE    = 24;
		inline constexpr float LABEL_WIDTH_RATIO  = 1.8F;
		inline constexpr float LABEL_HEIGHT_RATIO = 1.4F;
		inline constexpr float LABEL_GAP_RATIO    = 0.0625F;
		inline constexpr float LABEL_EDGE_INSET   = 1.0F;
		inline constexpr float TWO                = 2.0F;
		inline constexpr float HALF               = 0.5F;

		std::string format_coordinate(const double value) {
			std::ostringstream output;
			output << std::fixed << std::setprecision(value == std::round(value) ? 0 : 2) << value;
			return output.str();
		}

		float map_margin(const Opsiamethystos::Math::Geometry::Rectangle &bounds) {
			return std::min(bounds.width.value(), bounds.height.value()) * MAP_MARGIN_RATIO;
		}

		int coordinate_label_font_size(const float /*board_extent*/) {
			return LABEL_FONT_SIZE;
		}

		float coordinate_arrow_extent(const float margin) {
			const float head_half_width = margin * ARROW_HEAD_HALF_WIDTH_RATIO;
			const float half_thickness  = margin * ARROW_THICKNESS_RATIO * LINE_THICKNESS_MULTIPLIER / TWO;
			return head_half_width + half_thickness;
		}

		float coordinate_map_top_margin(const float board_extent) {
			const float margin        = board_extent * MAP_MARGIN_RATIO;
			const float font_size     = static_cast<float>(coordinate_label_font_size(board_extent));
			const float label_height  = font_size * LABEL_HEIGHT_RATIO;
			const float label_gap     = margin * LABEL_GAP_RATIO;
			const float arrow_extent  = coordinate_arrow_extent(margin);
			const float required_room = label_height + 2.0F * label_gap + 2.0F * arrow_extent + LABEL_EDGE_INSET;
			return std::max(margin, required_room);
		}

		float horizontal_arrow_y(const float map_top,
								 const float label_height,
								 const float label_gap,
								 const float arrow_extent) {
			return map_top - label_height - 2.0F * label_gap - arrow_extent;
		}

		float vertical_arrow_x(const float label_right_edge,
							   const float label_width,
							   const float label_gap,
							   const float arrow_extent) {
			return label_right_edge - label_width - label_gap - arrow_extent - LABEL_EDGE_INSET;
		}

		void draw_bidirectional_arrow(Opsiamethystos::Graphics::Panel::Components::Board &board,
									  const Opsiamethystos::Math::Geometry::Position      first,
									  const Opsiamethystos::Math::Geometry::Position      second,
									  const float                                         head_length,
									  const float                                         head_half_width,
									  const Opsiamethystos::Math::Geometry::Thickness     thickness,
									  const KShared::Colors::Color                       &color) {
			board.draw_arrow(first, second, head_length, head_half_width, thickness, color);
			board.draw_arrow(second, first, head_length, head_half_width, thickness, color);
		}

		void draw_coordinate_label(Opsiamethystos::Graphics::Panel::Components::Board &board,
								   const float                                         x,
								   const float                                         y,
								   const float                                         label_width,
								   const float                                         label_height,
								   const int                                           font_size,
								   const KShared::Colors::Color                       &color,
								   std::string                                         text) {
			const auto  measured = Opsiamethystos::Drivers::Font::measure_text(text, font_size);
			const float left     = std::round(x - measured.width * HALF);
			const float top      = std::round(y - measured.height * HALF);
			const auto  bounds =
				Opsiamethystos::Math::Geometry::Rectangle{{left + measured.width * HALF, top + measured.height * HALF},
														  Opsiamethystos::Math::Geometry::Width{label_width},
														  Opsiamethystos::Math::Geometry::Height{label_height}};
			board.draw_text(bounds, std::move(text), color, GreaterThanZeroValue<int>{font_size});
		}

		struct MapProjection {
				float origin_x;
				float origin_y;
				float minimum_x;
				float minimum_y;
				float scale;

				[[nodiscard]] Opsiamethystos::Math::Geometry::Position to_board_position(const double x,
																						 const double y) const {
					return {origin_x + (static_cast<float>(x) - minimum_x) * scale,
							origin_y + (static_cast<float>(y) - minimum_y) * scale};
				}
		};

		MapProjection make_map_projection(const Opsiamethystos::Math::Geometry::Rectangle &map,
										  const float                                      minimum_x,
										  const float                                      minimum_y,
										  const float                                      content_width,
										  const float                                      content_height) {
			const float map_width  = static_cast<float>(map.width.value());
			const float map_height = static_cast<float>(map.height.value());
			const float scale      = std::min(map_width / content_width, map_height / content_height);
			return {.origin_x  = map.left().value + (map_width - content_width * scale) / TWO,
					.origin_y  = map.top().value + (map_height - content_height * scale) / TWO,
					.minimum_x = minimum_x,
					.minimum_y = minimum_y,
					.scale     = scale};
		}

		struct SoilBounds {
				float minimum_x;
				float minimum_y;
				float maximum_x;
				float maximum_y;
		};

		SoilBounds compute_soil_bounds(const std::vector<Karkinolution::Networking::ClientSide::World::Soil> &soils) {
			SoilBounds bounds{std::numeric_limits<float>::max(),
							  std::numeric_limits<float>::max(),
							  std::numeric_limits<float>::lowest(),
							  std::numeric_limits<float>::lowest()};
			for (const auto &soil : soils) {
				const float radius = static_cast<float>(soil.radius.value);
				bounds.minimum_x   = std::min(bounds.minimum_x, static_cast<float>(soil.position.x) - radius);
				bounds.minimum_y   = std::min(bounds.minimum_y, static_cast<float>(soil.position.y) - radius);
				bounds.maximum_x   = std::max(bounds.maximum_x, static_cast<float>(soil.position.x) + radius);
				bounds.maximum_y   = std::max(bounds.maximum_y, static_cast<float>(soil.position.y) + radius);
			}
			return bounds;
		}
	} // namespace

	CreatureSpriteMap load_creature_sprites() {
		using CreatureSpecies = Karkinolution::Organisms::Entities::Creature::CreatureSpecies;

		CreatureSpriteMap sprites;
		const auto        sprites_directory = Opsiamethystos::Drivers::application_directory() / "assets" / "sprites";
		constexpr std::array<std::pair<CreatureSpecies, const char*>, 4> species_files{{
			{CreatureSpecies::CRAB, "crab-large.png"},
			{CreatureSpecies::FISH, "fish_large.png"},
			{CreatureSpecies::CROCODILE, "crocodile_large.png"},
			{CreatureSpecies::HIPPOPOTAMUS, "hippopotamus_large.png"},
		}};

		for (const auto &[specie, filename] : species_files) {
			const auto path = sprites_directory / filename;
			sprites.emplace(specie, std::make_shared<Opsiamethystos::Graphics::Texture>(path.string(), filename));
		}
		return sprites;
	}

	float creature_sprite_scale(const Karkinolution::Organisms::Entities::Creature::CreatureSpecies specie,
								const Opsiamethystos::Graphics::Texture                            &texture,
								const float                                                         target_width,
								const float                                                         target_height) {
		float scale = std::min(target_width / static_cast<float>(texture.get_width()),
							   target_height / static_cast<float>(texture.get_height()));
		if (specie == Karkinolution::Organisms::Entities::Creature::CreatureSpecies::CROCODILE) {
			// Multiplied by 1.49 because the crocodile sprite appeared too small in the visualization.
			scale *= 1.49F;
		}
		return scale;
	}

	Drawer::Drawer(uint64_t, uint64_t, Opsiamethystos::Graphics::Panel::Components::Board &board)
		: board(board)
		, creature_sprites(load_creature_sprites()) {}

	KShared::Colors::Color Drawer::soil_color(Karkinolution::Terrain::Soil::SoilTypes type) {
		using Karkinolution::Terrain::Soil::SoilTypes;

		switch (type) {
			case SoilTypes::DIRT:
				return KApp::Theme::soil_dirt;
			case SoilTypes::SAND:
				return KApp::Theme::soil_sand;
			case SoilTypes::ROCK:
				return KApp::Theme::soil_rock;
			case SoilTypes::WATER:
				return KApp::Theme::soil_water;
		}

		return KApp::Theme::soil_default;
	}

	KShared::Colors::Color
	Drawer::creature_color(Karkinolution::Organisms::Entities::Creature::CreatureSpecies specie) {
		using Karkinolution::Organisms::Entities::Creature::CreatureSpecies;

		switch (specie) {
			case CreatureSpecies::CRAB:
				return KApp::Theme::creature_crab;
			case CreatureSpecies::FISH:
				return KApp::Theme::creature_fish;
			case CreatureSpecies::CROCODILE:
				return KApp::Theme::creature_crocodile;
			case CreatureSpecies::HIPPOPOTAMUS:
				return KApp::Theme::creature_hippopotamus;
		}

		return KApp::Theme::creature_default;
	}

	Opsiamethystos::Math::Geometry::Rectangle Drawer::map_bounds() const {
		const auto board_bounds = board.get_bounds();
		const auto margin       = map_margin(board_bounds);
		const auto board_extent = std::min(board_bounds.width.value(), board_bounds.height.value());
		const auto top_margin   = coordinate_map_top_margin(board_extent);
		const auto left_margin  = 2.0F * margin + LABEL_EDGE_INSET;
		return Opsiamethystos::Math::Geometry::Rectangle::from_edges({board_bounds.left().value + left_margin},
																	 {board_bounds.top().value + top_margin},
																	 board_bounds.right(),
																	 board_bounds.floor());
	}

	void Drawer::draw_background() const {
		const auto map = map_bounds();

		board.draw_rectangle(map, KApp::Theme::map_background);
	}

	void Drawer::draw_coordinate_arrows(const World &world) const {
		const auto  board_bounds     = board.get_bounds();
		const auto  map              = map_bounds();
		const float board_extent     = std::min(board_bounds.width.value(), board_bounds.height.value());
		const float margin           = map_margin(board_bounds);
		const float arrow_head       = margin * ARROW_HEAD_LENGTH_RATIO;
		const float arrow_half_width = margin * ARROW_HEAD_HALF_WIDTH_RATIO;
		const float arrow_thickness  = margin * ARROW_THICKNESS_RATIO * LINE_THICKNESS_MULTIPLIER;
		const float line_edge_inset  = arrow_thickness * LINE_EDGE_INSET_RATIO;
		const auto  label_font_size  = coordinate_label_font_size(board_extent);
		const float label_width      = static_cast<float>(label_font_size) * LABEL_WIDTH_RATIO;
		const float label_height     = static_cast<float>(label_font_size) * LABEL_HEIGHT_RATIO;
		const float label_gap        = margin * LABEL_GAP_RATIO;
		const float arrow_extent     = coordinate_arrow_extent(margin);
		const float horizontal_y     = horizontal_arrow_y(map.top().value, label_height, label_gap, arrow_extent);
		const float label_right_edge = board_bounds.left().value + 2.0F * margin;
		const float vertical_x       = vertical_arrow_x(label_right_edge, label_width, label_gap, arrow_extent);
		const auto  arrow_color      = KApp::Theme::map_axes;

		const Opsiamethystos::Math::Geometry::Thickness thickness{arrow_thickness};
		draw_bidirectional_arrow(board,
								 {map.left().value + line_edge_inset, horizontal_y},
								 {map.right().value - line_edge_inset, horizontal_y},
								 arrow_head,
								 arrow_half_width,
								 thickness,
								 arrow_color);
		draw_bidirectional_arrow(board,
								 {vertical_x, map.top().value + line_edge_inset},
								 {vertical_x, map.floor().value - line_edge_inset},
								 arrow_head,
								 arrow_half_width,
								 thickness,
								 arrow_color);

		const float half_width       = static_cast<float>(world.get_size().width.value) / TWO;
		const float half_height      = static_cast<float>(world.get_size().height.value) / TWO;
		const float horizontal_label = map.top().value - label_height * HALF - label_gap;
		const float vertical_label_x = vertical_x + arrow_extent + label_gap + label_width * HALF;

		draw_coordinate_label(board,
							  map.left().value + label_width * HALF,
							  horizontal_label,
							  label_width,
							  label_height,
							  label_font_size,
							  arrow_color,
							  format_coordinate(-half_width));
		draw_coordinate_label(board,
							  map.right().value - label_width * HALF,
							  horizontal_label,
							  label_width,
							  label_height,
							  label_font_size,
							  arrow_color,
							  format_coordinate(half_width));
		draw_coordinate_label(board,
							  vertical_label_x,
							  map.top().value + label_height * HALF + label_gap,
							  label_width,
							  label_height,
							  label_font_size,
							  arrow_color,
							  format_coordinate(-half_height));
		draw_coordinate_label(board,
							  vertical_label_x,
							  map.floor().value - label_height * HALF - label_gap,
							  label_width,
							  label_height,
							  label_font_size,
							  arrow_color,
							  format_coordinate(half_height));
	}

	void Drawer::draw_soils(const World &world) const {
		if (world.get_soils().empty()) {
			return;
		}

		// Scale the occupied soil bounds instead of assuming a world origin or a
		// fixed displacement. This keeps the complete circles inside the map while
		// using the available drawing area for the soils that actually exist.
		const auto bounds     = compute_soil_bounds(world.get_soils());
		const auto projection = make_map_projection(map_bounds(),
													bounds.minimum_x,
													bounds.minimum_y,
													bounds.maximum_x - bounds.minimum_x,
													bounds.maximum_y - bounds.minimum_y);

		for (const auto &soil : world.get_soils()) {
			const Opsiamethystos::Math::Geometry::Circle soil_circle{
				projection.to_board_position(soil.position.x, soil.position.y),
				Opsiamethystos::Math::Geometry::Radius{static_cast<float>(soil.radius.value) * projection.scale}};
			board.draw_circle(soil_circle, soil_color(soil.type));
		}
	}

	void Drawer::draw_creatures(const World &world) const {
		const auto  map              = map_bounds();
		const float map_width        = static_cast<float>(map.width.value());
		const float map_height       = static_cast<float>(map.height.value());
		const float world_width      = static_cast<float>(world.get_size().width.value);
		const float world_height     = static_cast<float>(world.get_size().height.value);
		const float scale_x          = map_width / world_width;
		const float scale_y          = map_height / world_height;
		const float scale            = std::min(scale_x, scale_y);
		const float map_left         = map.left().value;
		const float map_top          = map.top().value;
		const float content_offset_x = (map_width - world_width * scale) / 2.0F;
		const float content_offset_y = (map_height - world_height * scale) / 2.0F;
		const float minimum_x        = -world_width / 2.0F;
		const float minimum_y        = -world_height / 2.0F;

		for (const auto &creature : world.get_creatures()) {
			const Opsiamethystos::Math::Geometry::Position creature_position{
				map_left + content_offset_x + (static_cast<float>(creature.position.x) - minimum_x) * scale,
				map_top + content_offset_y + (static_cast<float>(creature.position.y) - minimum_y) * scale};

			const float target_width =
				static_cast<float>(creature.morphology.size.width.value) * scale * CREATURE_VISUAL_SCALE_FACTOR;
			const float target_height =
				static_cast<float>(creature.morphology.size.height.value) * scale * CREATURE_VISUAL_SCALE_FACTOR;

			if (const auto sprite_it = creature_sprites.find(creature.specie); sprite_it != creature_sprites.end()
				&& sprite_it->second->get_width() > 0 && sprite_it->second->get_height() > 0) {
				const float sprite_scale =
					creature_sprite_scale(creature.specie, *sprite_it->second, target_width, target_height);
				board.draw_texture(sprite_it->second, creature_position, GreaterThanZeroValue<float>{sprite_scale});
				continue;
			}

			const Opsiamethystos::Math::Geometry::Rectangle creature_rectangle{
				creature_position,
				Opsiamethystos::Math::Geometry::Width{static_cast<double>(target_width)},
				Opsiamethystos::Math::Geometry::Height{static_cast<double>(target_height)}};
			board.draw_rectangle(creature_rectangle, creature_color(creature.specie));
		}
	}

	void Drawer::draw(const World &world) const {
		board.clear();
		draw_background();
		draw_soils(world);
		draw_creatures(world);
		draw_coordinate_arrows(world);
	}

} // namespace KApp::Graphics
