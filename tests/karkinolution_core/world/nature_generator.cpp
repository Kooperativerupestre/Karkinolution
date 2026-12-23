#include <algorithm>
#include <gtest/gtest.h>
#include <karkinolution/terrain/soil/soil.hpp>
#include <karkinolution/terrain/terrain_gen.hpp>
#include <karkinolution/world/nature_generator.hpp>
#include <random>
#include <shared/math/units.hpp>

using Karkinolution::Organisms::Nature::NatureGenerator;
using Karkinolution::Terrain::Territory;
using Karkinolution::Terrain::Soil::SoilTypes;
using Karkinolution::Terrain::Soil::SoilF::gen_soil_piece;
using KShared::Math::Geometry::Radius;
using KShared::Math::Units::Height;
using KShared::Math::Units::Size;
using KShared::Math::Units::Width;
using KShared::Math::Vec::Vec2;

namespace {
	Territory make_uniform_territory(const Size &size, SoilTypes soil_type, std::mt19937_64 &engine) {
		Territory    territory{size};
		const double step   = 5.0;
		const double half_w = size.width.value / 2.0;
		const double half_h = size.height.value / 2.0;
		const Radius soil_rad{2.0};

		for (double x = -half_w + soil_rad.value; x <= half_w - soil_rad.value; x += step) {
			for (double y = -half_h + soil_rad.value; y <= half_h - soil_rad.value; y += step) {
				auto piece = gen_soil_piece(soil_type, soil_rad, Vec2{x, y}, engine);
				territory.add(piece.id, std::move(piece));
			}
		}

		return territory;
	}
} // namespace

TEST(NatureGeneratorTests, empty_territory_produces_no_grass) {
	const Territory territory{Size{.width = Width{60.0}, .height = Height{60.0}}};
	std::mt19937_64 engine{123};

	const auto grasses = NatureGenerator::make_grasses(territory, engine);
	EXPECT_TRUE(grasses.empty());
}

TEST(NatureGeneratorTests, generated_grass_stays_within_territory_bounds_and_has_valid_fields) {
	const Size      size{.width = Width{120.0}, .height = Height{90.0}};
	std::mt19937_64 terrain_engine{42};
	const Territory territory =
		Karkinolution::Terrain::TerrainFactory::gen_terrain(size, 42, 0.05f, 5.0f, 0.55, 0.65, terrain_engine);

	std::mt19937_64 grass_engine{99};
	const auto      grasses = NatureGenerator::make_grasses(territory, grass_engine);

	ASSERT_FALSE(grasses.empty());

	const double expected_radius = std::min(size.width.value / 6.0, size.height.value / 6.0);
	const double half_w          = size.width.value / 2.0;
	const double half_h          = size.height.value / 2.0;

	for (const auto &grass : grasses) {
		EXPECT_GT(grass.id, 0);
		EXPECT_FLOAT_EQ(grass.quality.value(), 1.0f);
		EXPECT_TRUE(grass.matter.is_full());
		EXPECT_DOUBLE_EQ(grass.radius.value, expected_radius);
		EXPECT_GE(grass.position.x - grass.radius.value, -half_w);
		EXPECT_LE(grass.position.x + grass.radius.value, half_w);
		EXPECT_GE(grass.position.y - grass.radius.value, -half_h);
		EXPECT_LE(grass.position.y + grass.radius.value, half_h);
	}
}

TEST(NatureGeneratorTests, same_seed_reproduces_identical_grasses) {
	const Size      size{.width = Width{60.0}, .height = Height{60.0}};
	std::mt19937_64 terrain_engine{7};
	const Territory territory =
		Karkinolution::Terrain::TerrainFactory::gen_terrain(size, 7, 0.05f, 4.0f, 0.55, 0.65, terrain_engine);

	std::mt19937_64 engine_a{555};
	std::mt19937_64 engine_b{555};

	const auto grasses_a = NatureGenerator::make_grasses(territory, engine_a);
	const auto grasses_b = NatureGenerator::make_grasses(territory, engine_b);

	ASSERT_EQ(grasses_a.size(), grasses_b.size());
	for (std::size_t i = 0; i < grasses_a.size(); ++i) {
		EXPECT_EQ(grasses_a[i].id, grasses_b[i].id);
		EXPECT_DOUBLE_EQ(grasses_a[i].position.x, grasses_b[i].position.x);
		EXPECT_DOUBLE_EQ(grasses_a[i].position.y, grasses_b[i].position.y);
		EXPECT_DOUBLE_EQ(grasses_a[i].radius.value, grasses_b[i].radius.value);
	}
}

TEST(NatureGeneratorTests, dirt_territory_spawns_more_grass_than_water_territory) {
	const Size      size{.width = Width{60.0}, .height = Height{60.0}};
	std::mt19937_64 soil_engine_a{10};
	std::mt19937_64 soil_engine_b{10};

	const Territory dirt_territory  = make_uniform_territory(size, SoilTypes::DIRT, soil_engine_a);
	const Territory water_territory = make_uniform_territory(size, SoilTypes::WATER, soil_engine_b);

	std::mt19937_64 grass_engine_a{2026};
	std::mt19937_64 grass_engine_b{2026};

	const auto dirt_grasses  = NatureGenerator::make_grasses(dirt_territory, grass_engine_a);
	const auto water_grasses = NatureGenerator::make_grasses(water_territory, grass_engine_b);

	EXPECT_GT(dirt_grasses.size(), water_grasses.size());
}
