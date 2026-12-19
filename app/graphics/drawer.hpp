#pragma once
#include "karkinolution/organism/entities/creature/ontology.hpp"
#include "karkinolution/terrain/soil/soil.hpp"
#include "opsiamethystos/graphics/panel/components/board.hpp"
#include "opsiamethystos/graphics/texture.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"
#include "shared/core/color.hpp"

#include <app/aliases.hpp>
#include <cstdint>
#include <memory>
#include <unordered_map>

namespace KApp {
	namespace Graphics {
		using CreatureSpriteMap = std::unordered_map<Karkinolution::Organisms::Entities::Creature::CreatureSpecies,
													 std::shared_ptr<const Opsiamethystos::Graphics::Texture>>;

		CreatureSpriteMap load_creature_sprites();
		float             creature_sprite_scale(Karkinolution::Organisms::Entities::Creature::CreatureSpecies specie,
												const Opsiamethystos::Graphics::Texture                      &texture,
												float                                                         target_width,
												float                                                         target_height);

		class Drawer {
			private:

				Opsiamethystos::Graphics::Panel::Components::Board &board;
				CreatureSpriteMap                                   creature_sprites;

				static KShared::Colors::Color soil_color(Karkinolution::Terrain::Soil::SoilTypes type);
				static KShared::Colors::Color
				creature_color(Karkinolution::Organisms::Entities::Creature::CreatureSpecies specie);

				void                                      draw_background() const;
				void                                      draw_coordinate_arrows(const World &world) const;
				void                                      draw_soils(const World &world) const;
				void                                      draw_creatures(const World &world) const;
				Opsiamethystos::Math::Geometry::Rectangle map_bounds() const;

			public:

				Drawer(uint64_t, uint64_t, Opsiamethystos::Graphics::Panel::Components::Board &board);

				void draw(const World &world) const;
		};
	} // namespace Graphics
} // namespace KApp
