#pragma once
#include "karkinolution/terrain/soil/soil.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"
#include "shared/core/color.hpp"

#include <app/aliases.hpp>
#include <cstdint>

namespace KApp {
	namespace Graphics {
		class Drawer {
			private:

				uint64_t                                 width, height;
				Opsiamethystos::Math::Geometry::Position position;

				static KShared::Colors::Color soil_color(Karkinolution::Terrain::Soil::SoilTypes type);

			public:

				Drawer(uint64_t width, uint64_t height, Opsiamethystos::Math::Geometry::Position position);

				void draw(const World &world) const;
		};
	} // namespace Graphics
} // namespace KApp
