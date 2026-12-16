#include "karkinolution/terrain/terrain_gen.hpp"

#include "shared/functional/k_random.hpp"
#include "shared/math/units.hpp"

#include <FastNoise/FastNoise.h>
#include <cassert>
#include <karkinolution/terrain/soil/soil.hpp>
#include <karkinolution/terrain/terrain.hpp>
#include <shared/math/geometry/models.hpp>
#include <shared/math/physic/vec/model.hpp>
#include <utility>

namespace Karkinolution::Terrain::TerrainFactory {

	Soil::SoilTypes get_soil_type(const KShared::Math::LV::CT::SignedNormalizedValue<float> &factor) {

		const NormalizedValue<float> normalized_factor = (factor.value() + 1.0f) / 2.0f;

		if (normalized_factor.value() < 0.25f) {
			return Soil::SoilTypes::ROCK;
		}

		if (normalized_factor.value() < 0.5f) {
			return Soil::SoilTypes::DIRT;
		}

		if (normalized_factor.value() < 0.75f) {
			return Soil::SoilTypes::SAND;
		}

		return Soil::SoilTypes::WATER;
	}

	Territory gen_terrain(const KShared::Math::Units::Size &size,
						  int                               seed,
						  float                             scale,
						  float                             epsilon,
						  double                            min_factor,
						  double                            max_factor) {
		return gen_terrain(size,
						   seed,
						   scale,
						   epsilon,
						   min_factor,
						   max_factor,
						   KShared::Functional::KRandom::kglobal_engine.engine());
	}

	Territory gen_terrain(const KShared::Math::Units::Size &size,
						  int                               seed,
						  float                             scale,
						  float                             epsilon,
						  double                            min_factor,
						  double                            max_factor,
						  std::mt19937_64                  &engine) {
		// Radii are derived from the grid step, so factors must be sane.
		assert(epsilon > 0.0f);
		assert(min_factor <= max_factor);

		// Base noise: simplex, scaled to control the size of the soil regions
		// (a smaller scale gives larger, smoother regions).
		auto simplex = FastNoise::New<FastNoise::Simplex>();
		simplex->SetScale(scale);

		// Fractal Brownian motion on top of simplex: each octave adds finer detail,
		// so region borders are irregular instead of perfectly smooth blobs.
		auto terrain_noise = FastNoise::New<FastNoise::FractalFBm>();
		terrain_noise->SetSource(simplex);
		terrain_noise->SetOctaveCount(5);
		terrain_noise->SetGain(0.5f);       // each octave contributes half the amplitude of the previous one
		terrain_noise->SetLacunarity(2.0f); // each octave doubles the frequency

		Territory territory{size};

		// The radius is a consequence of the grid step (epsilon), not an independent
		// parameter. With a factor around 0.5-0.7, neighboring circles barely overlap
		// and almost no gaps remain between them.
		const double min_radius = epsilon * min_factor;
		const double max_radius = epsilon * max_factor;

		// Territory bounds are centered at the origin.
		const double half_width  = size.width.value / 2.0;
		const double half_height = size.height.value / 2.0;

		// Keep every center inside the bounds shrunk by the LARGEST possible radius,
		// so no circle sticks out of the territory and Territory::add() never rejects one.
		const double first_x = -half_width + max_radius;
		const double first_y = -half_height + max_radius;
		const double last_x  = half_width - max_radius;
		const double last_y  = half_height - max_radius;

		// The territory is smaller than a single circle: nothing fits, return it empty.
		if (last_x < first_x || last_y < first_y) {
			return territory;
		}

		// Number of grid columns/rows that fit between the first and last center.
		// Looping by integer index avoids the floating-point drift of `x += epsilon`,
		// which can accumulate error and skip the last column/row.
		const int cols = static_cast<int>(std::floor((last_x - first_x) / epsilon)) + 1;
		const int rows = static_cast<int>(std::floor((last_y - first_y) / epsilon)) + 1;

		for (int i = 0; i < cols; ++i) {
			for (int j = 0; j < rows; ++j) {

				// Circle center: one per grid cell.
				const Vec2 coord{first_x + i * epsilon, first_y + j * epsilon};

				// Sample the noise at the center; the value is in roughly [-1, 1].
				const auto noise_value =
					terrain_noise->GenSingle2D(static_cast<float>(coord.x), static_cast<float>(coord.y), seed);

				// Map the noise value to a soil type (ROCK / DIRT / SAND / WATER).
				const auto soil_type = TerrainFactory::get_soil_type(noise_value);

				// Small random variation in size so the terrain does not look
				// like a perfectly regular grid of identical circles.
				const auto radius =
					KShared::Functional::KRandom::RandomGenerators::generate(engine, min_radius, max_radius);

				auto soil = Soil::SoilF::gen_soil_piece(soil_type, radius, coord, engine);

				territory.add(soil.id, std::move(soil));
			}
		}

		return territory;
	}

} // namespace Karkinolution::Terrain::TerrainFactory
