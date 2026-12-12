#include "karkinolution/terrain/soil/soil.hpp"
#include "opsiamethystos/graphics/render/render.hpp"
#include "shared/core/color.hpp"

#include <algorithm>
#include <app/graphics/drawer.hpp>
#include <limits>

namespace KApp::Graphics {
	namespace {
		inline constexpr float CREATURE_VISUAL_SCALE_FACTOR = 75.0F;
	} // namespace

	Drawer::Drawer(uint64_t width, uint64_t height, Opsiamethystos::Math::Geometry::Position position)
		: width(width)
		, height(height)
		, position(position) {}

	KShared::Colors::Color Drawer::soil_color(Karkinolution::Terrain::Soil::SoilTypes type) {
		using Karkinolution::Terrain::Soil::SoilTypes;

		switch (type) {
			case SoilTypes::DIRT:
				return KShared::Colors::Presets::Brown;
			case SoilTypes::SAND:
				return KShared::Colors::Presets::Tan;
			case SoilTypes::ROCK:
				return KShared::Colors::Presets::Gray;
			case SoilTypes::WATER:
				return KShared::Colors::Presets::Blue;
		}

		return KShared::Colors::Presets::Gray;
	}

	KShared::Colors::Color
	Drawer::creature_color(Karkinolution::Organisms::Entities::Creature::CreatureSpecies specie) {
		using Karkinolution::Organisms::Entities::Creature::CreatureSpecies;

		switch (specie) {
			case CreatureSpecies::CRAB:
				return KShared::Colors::Presets::Red;
			case CreatureSpecies::FISH:
				return KShared::Colors::Presets::Cyan;
			case CreatureSpecies::CROCODILE:
				return KShared::Colors::Presets::Green;
			case CreatureSpecies::HIPPOPOTAMUS:
				return KShared::Colors::Presets::Orange;
		}

		return KShared::Colors::Presets::Gray;
	}

	void Drawer::draw_background() const {
		const Opsiamethystos::Math::Geometry::Rectangle map{
			position,
			Opsiamethystos::Math::Geometry::Width{static_cast<double>(width)},
			Opsiamethystos::Math::Geometry::Height{static_cast<double>(height)}};

		Opsiamethystos::Render::draw_rectangle(map, KShared::Colors::Presets::Silver);
	}

	void Drawer::draw_soils(const World &world) const {
		const Opsiamethystos::Math::Geometry::Rectangle map{
			position,
			Opsiamethystos::Math::Geometry::Width{static_cast<double>(width)},
			Opsiamethystos::Math::Geometry::Height{static_cast<double>(height)}};

		if (world.get_soils().empty()) {
			return;
		}

		float minimum_x = std::numeric_limits<float>::max();
		float minimum_y = std::numeric_limits<float>::max();
		float maximum_x = std::numeric_limits<float>::lowest();
		float maximum_y = std::numeric_limits<float>::lowest();
		for (const auto &soil : world.get_soils()) {
			const float radius = static_cast<float>(soil.radius.value);
			minimum_x          = std::min(minimum_x, static_cast<float>(soil.position.x) - radius);
			minimum_y          = std::min(minimum_y, static_cast<float>(soil.position.y) - radius);
			maximum_x          = std::max(maximum_x, static_cast<float>(soil.position.x) + radius);
			maximum_y          = std::max(maximum_y, static_cast<float>(soil.position.y) + radius);
		}

		const float content_width    = maximum_x - minimum_x;
		const float content_height   = maximum_y - minimum_y;
		const float scale_x          = static_cast<float>(width) / content_width;
		const float scale_y          = static_cast<float>(height) / content_height;
		const float scale            = std::min(scale_x, scale_y);
		const float map_left         = map.left().value;
		const float map_top          = map.top().value;
		const float content_offset_x = (static_cast<float>(width) - content_width * scale) / 2.0F;
		const float content_offset_y = (static_cast<float>(height) - content_height * scale) / 2.0F;

		for (const auto &soil : world.get_soils()) {
			// Scale the occupied soil bounds instead of assuming a world origin or a
			// fixed displacement. This keeps the complete circles inside the map while
			// using the available drawing area for the soils that actually exist.
			const Opsiamethystos::Math::Geometry::Position soil_position{
				map_left + content_offset_x + (static_cast<float>(soil.position.x) - minimum_x) * scale,
				map_top + content_offset_y + (static_cast<float>(soil.position.y) - minimum_y) * scale};

			const Opsiamethystos::Math::Geometry::Circle soil_circle{
				soil_position,
				Opsiamethystos::Math::Geometry::Radius{static_cast<float>(soil.radius.value) * scale}};
			Opsiamethystos::Render::draw_circle(soil_circle, soil_color(soil.type));
		}
	}

	void Drawer::draw_creatures(const World &world) const {
		const float world_width      = static_cast<float>(world.get_size().width.value);
		const float world_height     = static_cast<float>(world.get_size().height.value);
		const float scale_x          = static_cast<float>(width) / world_width;
		const float scale_y          = static_cast<float>(height) / world_height;
		const float scale            = std::min(scale_x, scale_y);
		const float map_left         = position.x - static_cast<float>(width) / 2.0F;
		const float map_top          = position.y - static_cast<float>(height) / 2.0F;
		const float content_offset_x = (static_cast<float>(width) - world_width * scale) / 2.0F;
		const float content_offset_y = (static_cast<float>(height) - world_height * scale) / 2.0F;
		const float minimum_x        = -world_width / 2.0F;
		const float minimum_y        = -world_height / 2.0F;

		for (const auto &creature : world.get_creatures()) {
			const Opsiamethystos::Math::Geometry::Position creature_position{
				map_left + content_offset_x + (static_cast<float>(creature.position.x) - minimum_x) * scale,
				map_top + content_offset_y + (static_cast<float>(creature.position.y) - minimum_y) * scale};

			const Opsiamethystos::Math::Geometry::Rectangle creature_rectangle{
				creature_position,
				Opsiamethystos::Math::Geometry::Width{static_cast<double>(creature.morphology.size.width.value) * scale
													  * CREATURE_VISUAL_SCALE_FACTOR},
				Opsiamethystos::Math::Geometry::Height{static_cast<double>(creature.morphology.size.height.value)
													   * scale * CREATURE_VISUAL_SCALE_FACTOR}};
			Opsiamethystos::Render::draw_rectangle(creature_rectangle, creature_color(creature.specie));
		}
	}

	void Drawer::draw(const World &world) const {
		draw_background();
		draw_creatures(world);
	}

} // namespace KApp::Graphics
