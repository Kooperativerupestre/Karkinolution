#pragma once

#include "shared/math/stats/compile_values.hpp"

#include <FastNoise/FastNoise.h>
#include <karkinolution/terrain/soil/soil.hpp>
#include <karkinolution/terrain/terrain.hpp>
#include <random>
#include <shared/math/geometry/models.hpp>
#include <shared/math/physic/vec/model.hpp>

namespace Karkinolution {
	namespace Terrain {
		namespace TerrainFactory {
			struct TerrainScale {
					static constexpr float NORMAL     = 0.1f;
					static constexpr float SMALL      = 0.01f;
					static constexpr float FRAGMENTED = 0.001f;
			};

			inline constexpr TerrainScale GLOBAL_SCALE{};

			Soil::SoilTypes get_soil_type(const KShared::Math::LV::CT::SignedNormalizedValue<float> &factor);

			Territory gen_terrain(const KShared::Math::Units::Size &size,
								  int                               seed,
								  float                             scale,
								  float                             epsilon,
								  double                            min_factor = 0.55,
								  double                            max_factor = 0.65);

			Territory gen_terrain(const KShared::Math::Units::Size &size,
								  int                               seed,
								  float                             scale,
								  float                             epsilon,
								  double                            min_factor,
								  double                            max_factor,
								  std::mt19937_64                  &engine);


		} // namespace TerrainFactory
	} // namespace Terrain
} // namespace Karkinolution
