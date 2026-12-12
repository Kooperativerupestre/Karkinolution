#pragma once
#include "karkinolution/organism/entities/creature/ontology.hpp"
#include "karkinolution/terrain/soil/soil.hpp"
#include "opsiamethystos/graphics/panel/components/board.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"
#include "shared/core/color.hpp"

#include <app/aliases.hpp>
#include <cstdint>

namespace KApp {
	namespace Graphics {
		class Drawer {
			private:

				uint64_t                                            width, height;
				Opsiamethystos::Graphics::Panel::Components::Board &board;

				static KShared::Colors::Color soil_color(Karkinolution::Terrain::Soil::SoilTypes type);
				static KShared::Colors::Color
				creature_color(Karkinolution::Organisms::Entities::Creature::CreatureSpecies specie);

				void draw_background() const;
				void draw_soils(const World &world) const;
				void draw_creatures(const World &world) const;

			public:

				Drawer(uint64_t width, uint64_t height, Opsiamethystos::Graphics::Panel::Components::Board &board);

				void draw(const World &world) const;
		};
	} // namespace Graphics
} // namespace KApp
