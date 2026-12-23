#pragma once
#include "karkinolution/organism/nature/grass/grass.hpp"
#include "shared/core/id.hpp"
#include "shared/math/stats/compile_values.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <karkinolution/global_aliasses.hpp>
#include <karkinolution/terrain/terrain.hpp>
#include <random>
#include <vector>

namespace Karkinolution {
	namespace Organisms {
		namespace Nature {
			class NatureGenerator {
				private:

					struct SoilCounts {
							std::size_t rock  = 0;
							std::size_t dirt  = 0;
							std::size_t sand  = 0;
							std::size_t water = 0;

							[[nodiscard]] std::size_t total() const noexcept {
								return rock + dirt + sand + water;
							}
					};

					struct GrassCandidate {
							Vec2                            position;
							KShared::Math::Geometry::Radius radius;
					};

					// Each factor represents how much a single occurrence of that soil type shifts
					// the grass spawn probability when normalized across the total soil count.
					static constexpr SignedNormalizedValue<float> ROCK_FACTOR_FOR_GEN_GRASS  = -0.4f;
					static constexpr SignedNormalizedValue<float> DIRT_FACTOR_FOR_GEN_GRASS  = 0.9f;
					static constexpr SignedNormalizedValue<float> SAND_FACTOR_FOR_GEN_GRASS  = 0.2f;
					static constexpr SignedNormalizedValue<float> WATER_FACTOR_FOR_GEN_GRASS = -0.6f;

					// Stage 1: Trace all candidate grass circles across the territory grid.
					[[nodiscard]] static std::vector<GrassCandidate>
					trace_grass_candidates(const Terrain::Territory &territory, double fixed_grass_radius) {
						std::vector<GrassCandidate> candidates;
						if (fixed_grass_radius <= 0.0) {
							return candidates;
						}

						const double width  = territory.size().width.value;
						const double height = territory.size().height.value;

						const std::size_t max_horizontal_soil_count =
							static_cast<std::size_t>(std::ceil(width / fixed_grass_radius));
						const std::size_t max_vertical_soil_count =
							static_cast<std::size_t>(std::ceil(height / fixed_grass_radius));

						// Territory bounds are centered at the origin; inset by radius so circles stay inside.
						const double half_width  = width / 2.0;
						const double half_height = height / 2.0;
						const double first_x     = -half_width + fixed_grass_radius;
						const double first_y     = -half_height + fixed_grass_radius;
						const double last_x      = half_width - fixed_grass_radius;
						const double last_y      = half_height - fixed_grass_radius;

						if (last_x < first_x || last_y < first_y) {
							return candidates;
						}

						const KShared::Math::Geometry::Radius radius{fixed_grass_radius};

						for (std::size_t ix = 0; ix < max_horizontal_soil_count; ++ix) {
							const double x = first_x + static_cast<double>(ix) * fixed_grass_radius;
							if (x > last_x) {
								break;
							}

							for (std::size_t iy = 0; iy < max_vertical_soil_count; ++iy) {
								const double y = first_y + static_cast<double>(iy) * fixed_grass_radius;
								if (y > last_y) {
									break;
								}

								candidates.push_back(GrassCandidate{.position = Vec2{x, y}, .radius = radius});
							}
						}

						return candidates;
					}

					// Stage 2: Query the territory within a candidate radius and count each biome/soil type.
					[[nodiscard]] static SoilCounts count_soils_in_radius(const Terrain::Territory &territory,
																		  const GrassCandidate     &candidate) {
						SoilCounts  counts;
						const auto  soil_ids = territory.find(candidate.radius, candidate.position);
						const auto &registry = territory.registry();

						for (const auto soil_id : soil_ids) {
							const auto &soil = registry.at(soil_id);
							switch (soil.type) {
								case Terrain::Soil::SoilTypes::ROCK:
									++counts.rock;
									break;
								case Terrain::Soil::SoilTypes::DIRT:
									++counts.dirt;
									break;
								case Terrain::Soil::SoilTypes::SAND:
									++counts.sand;
									break;
								case Terrain::Soil::SoilTypes::WATER:
									++counts.water;
									break;
							}
						}

						return counts;
					}

					// Stage 3: Compute the grass spawn probability from the local biome counts.
					// Logically, grass cannot grow on water, though the current implementation does not
					// exclude water cells yet.
					// TODO: Improve nature generation to handle biome constraints more accurately.
					[[nodiscard]] static NormalizedValue<float>
					get_probability_of_raise_grass(const SoilCounts &counts) {
						const std::size_t total = counts.total();
						assert(total > 0);

						NormalizedValue<float> probability{1.0f};

						const SignedNormalizedValue<float> local_rock_factor  = ROCK_FACTOR_FOR_GEN_GRASS / total;
						const SignedNormalizedValue<float> local_dirt_factor  = DIRT_FACTOR_FOR_GEN_GRASS / total;
						const SignedNormalizedValue<float> local_sand_factor  = SAND_FACTOR_FOR_GEN_GRASS / total;
						const SignedNormalizedValue<float> local_water_factor = WATER_FACTOR_FOR_GEN_GRASS / total;

						// Each local factor represents how much one soil unit of that type adds or
						// subtracts from the final spawn probability.
						probability += local_rock_factor.value() * static_cast<float>(counts.rock);
						probability += local_dirt_factor.value() * static_cast<float>(counts.dirt);
						probability += local_sand_factor.value() * static_cast<float>(counts.sand);
						probability += local_water_factor.value() * static_cast<float>(counts.water);

						return probability;
					}

					// Stage 4: Sample whether a grass patch should spawn for the computed probability.
					[[nodiscard]] static bool should_spawn_grass(NormalizedValue<float> probability,
																 std::mt19937_64       &engine) {
						std::bernoulli_distribution dist(static_cast<double>(probability.value()));
						return dist(engine);
					}

					[[nodiscard]] static Grass::Grass create_grass(const GrassCandidate &candidate,
																   std::mt19937_64      &engine) {
						return Grass::Grass{
							.id       = KShared::Core::Id::gen_id(engine),
							.quality  = Quality{1.0f},
							.position = candidate.position,
							.radius   = candidate.radius,
							.matter   = Grass::GrassMatter{100.0f, 100.0f},
						};
					}

				public:

					static std::vector<Grass::Grass> make_grasses(const Terrain::Territory &territory,
																  std::mt19937_64          &engine) {
						const double fixed_grass_radius =
							std::min(territory.size().width.value / 6.0, territory.size().height.value / 6.0);

						// Step 1: Trace all possible grass candidate circles within the territory.
						const auto candidates = trace_grass_candidates(territory, fixed_grass_radius);

						std::vector<Grass::Grass> grasses;
						grasses.reserve(candidates.size());

						// Step 2-4: For each candidate, count overlapping biomes, evaluate spawn probability,
						// and decide whether to instantiate the grass.
						for (const auto &candidate : candidates) {
							const SoilCounts counts = count_soils_in_radius(territory, candidate);
							if (counts.total() == 0) {
								continue;
							}

							const NormalizedValue<float> probability = get_probability_of_raise_grass(counts);
							if (should_spawn_grass(probability, engine)) {
								grasses.push_back(create_grass(candidate, engine));
							}
						}

						return grasses;
					}
			};
		} // namespace Nature
	} // namespace Organisms
} // namespace Karkinolution