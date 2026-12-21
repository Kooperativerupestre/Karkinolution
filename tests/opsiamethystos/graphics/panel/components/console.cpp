#include <gtest/gtest.h>
#include <opsiamethystos/graphics/panel/components/medium_level/console.hpp>
#include <opsiamethystos/math/geometry/geometry.hpp>
#include <string>
#include <vector>

namespace Geometry    = Opsiamethystos::Math::Geometry;
namespace Components  = Opsiamethystos::Graphics::Panel::Components;
namespace MediumLevel = Components::MediumLevel;

TEST(Console, StartsEmpty) {
	const MediumLevel::Console console{
		Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{200}, Geometry::Height{100}}};

	EXPECT_TRUE(console.get_lines().empty());
	EXPECT_EQ(console.line_count(), 0U);
}

TEST(Console, AppendsLinesInOrderAndReportsTheirCount) {
	MediumLevel::Console console{
		Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{200}, Geometry::Height{100}}};

	console.append_line("first");
	console.append_line("second");

	ASSERT_EQ(console.line_count(), 2U);
	EXPECT_EQ(console.get_lines(), (std::vector<std::string>{"first", "second"}));
}
