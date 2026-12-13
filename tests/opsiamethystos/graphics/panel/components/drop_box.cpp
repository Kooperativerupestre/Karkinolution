#include <gtest/gtest.h>
#include <opsiamethystos/drivers/font.hpp>
#include <opsiamethystos/drivers/keyboard.hpp>
#include <opsiamethystos/drivers/mouse.hpp>
#include <opsiamethystos/graphics/panel/components/component.hpp>
#include <opsiamethystos/graphics/panel/components/low_level/drop_box.hpp>
#include <opsiamethystos/math/geometry/geometry.hpp>
#include <shared/core/color.hpp>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
	namespace Geometry   = Opsiamethystos::Math::Geometry;
	namespace Font       = Opsiamethystos::Drivers::Font;
	namespace Keyboard   = Opsiamethystos::Drivers::Keyboard;
	namespace Mouse      = Opsiamethystos::Drivers::Mouse;
	namespace Components = Opsiamethystos::Graphics::Panel::Components;
	namespace LowLevel   = Components::LowLevel;

	using KShared::Colors::Presets::Black;
	using KShared::Colors::Presets::Blue;
	using KShared::Colors::Presets::Green;
	using KShared::Colors::Presets::Red;
	using KShared::Colors::Presets::White;

	struct ScriptedMouse {
			Geometry::Position cursor{0, 0};
			bool               left_went_down = false;
			bool               left_down      = false;
			float              wheel          = 0.0F;

			Mouse::Source source() {
				return Mouse::Source{.cursor_position =
										 [this] {
											 return cursor;
										 },
									 .was_pressed =
										 [this](const Mouse::Buttons button) {
											 return left_went_down && button == Mouse::Buttons::LEFT;
										 },
									 .is_down =
										 [this](const Mouse::Buttons button) {
											 return left_down && button == Mouse::Buttons::LEFT;
										 },
									 .wheel_move =
										 [this] {
											 return wheel;
										 }};
			}
	};

	struct ScriptedKeyboard {
			Keyboard::Source source() {
				return Keyboard::Source{.key_pressed = [](const Keyboard::Key) {
					return false;
				}};
			}
	};

	LowLevel::DropBox make_drop_box(ScriptedMouse &mouse, ScriptedKeyboard &keyboard) {
		return LowLevel::DropBox{
			Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{100}},
			{"Female", "Male", "None"},
			0,
			KShared::Math::LV::CT::GreaterThanZeroValue<float>{20.0F},
			KShared::Math::LV::CT::GreaterThanZeroValue<int>{16},
			Black,
			White,
			Blue,
			Red,
			Green,
			mouse.source(),
			keyboard.source(),
			[](const std::string_view text, const int32_t) {
				return Font::TextMeasurement{static_cast<float>(text.size() * 10U), 20.0F};
			}};
	}

	void click(LowLevel::DropBox &drop_box, ScriptedMouse &mouse, const Geometry::Position position) {
		mouse.cursor         = position;
		mouse.left_went_down = true;
		mouse.left_down      = true;
		drop_box.handle_input({0, 0});
		mouse.left_went_down = false;
		mouse.left_down      = false;
	}
} // namespace

TEST(DropBox, StartsClosedAndOpensFromItsField) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             drop_box = make_drop_box(mouse, keyboard);

	EXPECT_FALSE(drop_box.is_open());
	click(drop_box, mouse, {0, -40});

	EXPECT_TRUE(drop_box.is_open());
}

TEST(DropBox, AListClickChangesSelectionAndAnOutsideClickClosesIt) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             drop_box = make_drop_box(mouse, keyboard);

	click(drop_box, mouse, {0, -40});
	click(drop_box, mouse, {0, 0});
	EXPECT_EQ(drop_box.get_selected(), "Male");
	EXPECT_TRUE(drop_box.is_open());

	click(drop_box, mouse, {200, 200});
	EXPECT_FALSE(drop_box.is_open());
	EXPECT_EQ(drop_box.get_selected(), "Male");
}

TEST(DropBox, ExtractReturnsTheSelectionClosesAndPreservesIt) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             drop_box = make_drop_box(mouse, keyboard);
	click(drop_box, mouse, {0, -40});
	click(drop_box, mouse, {0, 20});

	EXPECT_EQ(drop_box.extract_input(), "None");
	EXPECT_FALSE(drop_box.is_open());
	EXPECT_EQ(drop_box.get_selected(), "None");
}

TEST(DropBox, ReservesTheCompleteExpandedFootprint) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	const auto       drop_box = make_drop_box(mouse, keyboard);

	EXPECT_EQ(drop_box.get_bounds(),
			  (Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{100}}));
	EXPECT_EQ(drop_box.get_field_bounds(),
			  (Geometry::Rectangle{Geometry::Position{0, -40}, Geometry::Width{100}, Geometry::Height{20}}));
	EXPECT_EQ(drop_box.get_list_bounds(),
			  (Geometry::Rectangle{Geometry::Position{0, 10}, Geometry::Width{100}, Geometry::Height{80}}));
}

TEST(DropBox, MovesTheFieldAndListTogetherWhenItsSlotChanges) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             drop_box = make_drop_box(mouse, keyboard);
	const auto slot = Geometry::Rectangle{Geometry::Position{20, 30}, Geometry::Width{120}, Geometry::Height{140}};

	EXPECT_TRUE(drop_box.set_slot(slot));
	EXPECT_EQ(drop_box.get_bounds(), slot);
	EXPECT_EQ(drop_box.get_field_bounds(),
			  (Geometry::Rectangle{Geometry::Position{20, -30}, Geometry::Width{120}, Geometry::Height{20}}));
	EXPECT_EQ(drop_box.get_list_bounds(),
			  (Geometry::Rectangle{Geometry::Position{20, 40}, Geometry::Width{120}, Geometry::Height{120}}));
}

TEST(DropBox, RejectsAFootprintThatCannotContainTheFieldAndList) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;

	EXPECT_THROW(
		(LowLevel::DropBox{Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{20}},
						   {"Only"},
						   0,
						   KShared::Math::LV::CT::GreaterThanZeroValue<float>{20.0F},
						   KShared::Math::LV::CT::GreaterThanZeroValue<int>{16},
						   Black,
						   White,
						   Blue,
						   Red,
						   Green,
						   mouse.source(),
						   keyboard.source()}),
		std::invalid_argument);
}

TEST(DropBox, IsAnAllComponentsAlternative) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             component = Components::Component{Components::AllComponents{make_drop_box(mouse, keyboard)}};

	EXPECT_EQ(component.get_bound_type(), std::type_index(typeid(Geometry::Rectangle)));
}
