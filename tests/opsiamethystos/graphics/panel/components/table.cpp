#include "opsiamethystos/graphics/panel/components/medium_level/table.hpp"

#include <gtest/gtest.h>
#include <stdexcept>
#include <string>
#include <vector>

using namespace Opsiamethystos::Graphics::Panel::Components::MediumLevel;
using Opsiamethystos::Math::Geometry::Height;
using Opsiamethystos::Math::Geometry::Position;
using Opsiamethystos::Math::Geometry::Rectangle;
using Opsiamethystos::Math::Geometry::Width;

namespace {
	// Keep repeated geometry setup consistent so tests focus on the table invariant under test.
	Rectangle bounds(const double width = 400.0, const double height = 200.0) {
		return {Position{200, 100}, Width{width}, Height{height}};
	}
} // namespace

TEST(Table, StoresNamedColumnsAndApplicationSuppliedRows) {
	Table table{bounds(), {"Name", "Species"}, {{"Ari", "Crab"}, {"Mira", "Fish"}}};

	EXPECT_EQ(table.headers(), (std::vector<std::string>{"Name", "Species"}));
	EXPECT_EQ(table.rows(), (std::vector<std::vector<std::string>>{{"Ari", "Crab"}, {"Mira", "Fish"}}));
	EXPECT_EQ(table.get_bounds(), bounds());
}

TEST(Table, RequiresAtLeastOneNamedColumn) {
	EXPECT_THROW((Table{bounds(), {}, {}}), std::invalid_argument);
}

TEST(Table, RejectsRowsThatDoNotMatchTheColumnCount) {
	EXPECT_THROW((Table{bounds(), {"Name", "Species"}, {{"Ari"}}}), std::invalid_argument);
	EXPECT_THROW((Table{bounds(), {"Name"}, {{"Ari", "Crab"}}}), std::invalid_argument);
}

TEST(Table, RejectsInvalidReplacementWithoutChangingExistingRows) {
	Table table{bounds(), {"Name", "Species"}, {{"Ari", "Crab"}}};

	EXPECT_THROW(table.set_rows({{"Mira"}}), std::invalid_argument);
	EXPECT_EQ(table.rows(), (std::vector<std::vector<std::string>>{{"Ari", "Crab"}}));
}

TEST(Table, AcceptsAnEmptyDatasetAndAnEmptyReplacement) {
	Table table{bounds(), {"Name", "Species"}, {}};

	EXPECT_TRUE(table.rows().empty());
	table.set_rows({});
	EXPECT_TRUE(table.rows().empty());
}

TEST(Table, RefusesSlotsThatCannotFitColumnsOrTheHeaderRow) {
	Table      table{bounds(), {"Name", "Species"}, {{"Ari", "Crab"}}, Height{36}};
	const auto original_bounds = table.get_bounds();

	EXPECT_FALSE(table.set_slot(bounds(1.0, 100.0)));
	EXPECT_FALSE(table.set_slot(bounds(400.0, 20.0)));
	EXPECT_EQ(table.get_bounds(), original_bounds);
}
