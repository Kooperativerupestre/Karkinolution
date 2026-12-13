#include <gtest/gtest.h>
#include <memory>
#include <opsiamethystos/drivers/keyboard.hpp>
#include <opsiamethystos/drivers/mouse.hpp>
#include <opsiamethystos/graphics/panel/components/component.hpp>
#include <opsiamethystos/graphics/panel/components/low_level/list_box.hpp>
#include <opsiamethystos/graphics/panel/panel.hpp>
#include <opsiamethystos/math/geometry/geometry.hpp>
#include <optional>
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
			bool up    = false;
			bool down  = false;
			bool enter = false;

			Keyboard::Source source() {
				return Keyboard::Source{.key_pressed = [this](const Keyboard::Key key) {
					switch (key) {
						case Keyboard::Key::UP:
							return up;
						case Keyboard::Key::DOWN:
							return down;
						case Keyboard::Key::ENTER:
							return enter;
						default:
							return false;
					}
				}};
			}
	};

	LowLevel::ListBox make_list_box(ScriptedMouse                        &mouse,
									ScriptedKeyboard                     &keyboard,
									std::vector<std::string>              labels = {"Female", "Male", "None"},
									std::size_t                           initial_selection = 0,
									std::optional<KShared::Colors::Color> background_color  = Black) {
		return LowLevel::ListBox{
			Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{60}},
			std::move(labels),
			initial_selection,
			KShared::Math::LV::CT::GreaterThanZeroValue<float>{20.0F},
			KShared::Math::LV::CT::GreaterThanZeroValue<int>{16},
			background_color,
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

	LowLevel::ListBox make_list_box(ScriptedMouse           &mouse,
									std::vector<std::string> labels            = {"Female", "Male", "None"},
									std::size_t              initial_selection = 0) {
		static ScriptedKeyboard keyboard;
		keyboard.up    = false;
		keyboard.down  = false;
		keyboard.enter = false;
		return make_list_box(mouse, keyboard, std::move(labels), initial_selection);
	}

	void click(LowLevel::ListBox &list_box, ScriptedMouse &mouse, const Geometry::Position &position) {
		mouse.cursor         = position;
		mouse.left_went_down = true;
		mouse.left_down      = true;
		list_box.handle_input({100, 100});
		mouse.left_went_down = false;
		mouse.left_down      = false;
	}

	void wheel(LowLevel::ListBox &list_box, ScriptedMouse &mouse, const float amount) {
		mouse.cursor = {100, 100};
		mouse.wheel  = amount;
		list_box.handle_input({100, 100});
		mouse.wheel = 0.0F;
	}
} // namespace

TEST(ListBox, ConstructsWithOneSelectedLabel) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	const auto       list_box = make_list_box(mouse, keyboard, {"Female", "Male", "None"}, 1);

	EXPECT_EQ(list_box.get_selected(), "Male");
	EXPECT_EQ(list_box.get_selected_index(), 1U);
}

TEST(ListBox, KeepsAnExplicitBackgroundColor) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	const auto       list_box = make_list_box(mouse, keyboard);

	ASSERT_TRUE(list_box.get_background_color().has_value());
	EXPECT_EQ(list_box.get_background_color().value(), Black);
}

TEST(ListBox, NulloptLeavesTheBackgroundTransparent) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	const auto       list_box = make_list_box(mouse, keyboard, {"Female"}, 0, std::nullopt);

	EXPECT_FALSE(list_box.get_background_color().has_value());
	EXPECT_EQ(list_box.get_bounds(),
			  (Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{60}}));
}

TEST(ListBox, RejectsInvalidConstruction) {
	ScriptedMouse mouse;

	EXPECT_THROW(make_list_box(mouse, {}), std::invalid_argument);
	EXPECT_THROW(make_list_box(mouse, {"same", "same"}), std::invalid_argument);
	EXPECT_THROW(make_list_box(mouse, {"one", "two"}, 2), std::invalid_argument);
	EXPECT_THROW(make_list_box(mouse, {std::string{"bad\xC3"}}), std::invalid_argument);
}

TEST(ListBox, AllowsAnEmptyLabel) {
	ScriptedMouse mouse;
	const auto    list_box = make_list_box(mouse, {"", "Male"});

	EXPECT_TRUE(list_box.get_selected().empty());
}

TEST(ListBox, LongLabelsDoNotChangeTheFixedBoxBounds) {
	ScriptedMouse mouse;
	const auto    expected = Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{60}};
	const auto    list_box = make_list_box(mouse, {"A label much longer than the fixed list box width"});

	EXPECT_EQ(list_box.get_bounds(), expected);
}

TEST(ListBox, LongLabelsCreateAHorizontalScrollbar) {
	ScriptedMouse mouse;
	const auto    list_box = make_list_box(mouse, {"A label much longer than the fixed list box width"});

	EXPECT_TRUE(list_box.get_horizontal_scrollbar_track_bounds().has_value());
	EXPECT_TRUE(list_box.get_horizontal_scrollbar_thumb_bounds().has_value());
	EXPECT_FLOAT_EQ(list_box.get_horizontal_scroll(), 0.0F);
}

TEST(ListBox, DraggingTheHorizontalScrollbarRevealsTheRightSideOfALongLabel) {
	ScriptedMouse mouse;
	auto          list_box = make_list_box(mouse, {"A label much longer than the fixed list box width"});

	const auto               track = list_box.get_horizontal_scrollbar_track_bounds().value();
	const auto               thumb = list_box.get_horizontal_scrollbar_thumb_bounds().value();
	const Geometry::Position origin{100, 100};
	mouse.cursor         = {static_cast<float>(origin.x + thumb.position.x + thumb.width.value() / 2.0F),
							static_cast<float>(origin.y + thumb.position.y + thumb.height.value() / 2.0F)};
	mouse.left_went_down = true;
	mouse.left_down      = true;
	list_box.handle_input(origin);
	mouse.left_went_down = false;
	mouse.cursor         = {static_cast<float>(origin.x + track.right().value), mouse.cursor.y};
	list_box.handle_input(origin);

	EXPECT_GT(list_box.get_horizontal_scroll(), 0.0F);

	mouse.left_down = false;
	list_box.handle_input(origin);
}

TEST(ListBox, PreservesMultiByteUtf8LabelsExactly) {
	ScriptedMouse mouse;
	const auto    list_box = make_list_box(mouse, {"Fêmea", "Macho", "なし"}, 1);

	EXPECT_EQ(list_box.get_selected(), "Macho");
	EXPECT_EQ(list_box.get_labels()[0], "Fêmea");
	EXPECT_EQ(list_box.get_labels()[2], "なし");
}

TEST(ListBox, AClickSelectsEachVisibleRow) {
	ScriptedMouse mouse;
	auto          list_box = make_list_box(mouse);

	click(list_box, mouse, {100, 80});
	EXPECT_EQ(list_box.get_selected(), "Female");
	click(list_box, mouse, {100, 100});
	EXPECT_EQ(list_box.get_selected(), "Male");
	click(list_box, mouse, {100, 120});
	EXPECT_EQ(list_box.get_selected(), "None");
}

TEST(ListBox, UpAndDownMoveTheHighlightWithoutChangingSelection) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             list_box = make_list_box(mouse, keyboard);

	click(list_box, mouse, {100, 100});
	keyboard.down = true;
	list_box.handle_input({100, 100});
	keyboard.down = false;

	EXPECT_EQ(list_box.get_highlighted_index(), 2U);
	EXPECT_EQ(list_box.get_selected_index(), 1U);

	keyboard.up = true;
	list_box.handle_input({100, 100});
	keyboard.up = false;
	EXPECT_EQ(list_box.get_highlighted_index(), 1U);
	EXPECT_EQ(list_box.get_selected_index(), 1U);
}

TEST(ListBox, EnterConfirmsTheHighlightedRowAndFocusIsLostOutsideTheBox) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             list_box = make_list_box(mouse, keyboard);

	click(list_box, mouse, {100, 80});
	keyboard.down = true;
	list_box.handle_input({100, 100});
	keyboard.down  = false;
	keyboard.enter = true;
	list_box.handle_input({100, 100});
	keyboard.enter = false;

	EXPECT_EQ(list_box.get_selected(), "Male");
	EXPECT_TRUE(list_box.is_focused());

	click(list_box, mouse, {300, 300});
	keyboard.down = true;
	list_box.handle_input({100, 100});
	keyboard.down = false;

	EXPECT_FALSE(list_box.is_focused());
	EXPECT_EQ(list_box.get_highlighted_index(), 1U);
}

TEST(ListBox, KeyboardNavigationScrollsToKeepTheHighlightedRowVisible) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             list_box = make_list_box(mouse, keyboard, {"one", "two", "three", "four", "five", "six"});

	click(list_box, mouse, {100, 80});
	for (int step = 0; step < 3; ++step) {
		keyboard.down = true;
		list_box.handle_input({100, 100});
		keyboard.down = false;
	}

	EXPECT_EQ(list_box.get_highlighted_index(), 3U);
	EXPECT_FLOAT_EQ(list_box.get_vertical_scroll(), 20.0F);
	EXPECT_EQ(list_box.get_selected_index(), 0U);

	for (int step = 0; step < 3; ++step) {
		keyboard.up = true;
		list_box.handle_input({100, 100});
		keyboard.up = false;
	}

	EXPECT_EQ(list_box.get_highlighted_index(), 0U);
	EXPECT_FLOAT_EQ(list_box.get_vertical_scroll(), 0.0F);
}

TEST(ListBox, ClickOutsideDoesNotChangeSelection) {
	ScriptedMouse mouse;
	auto          list_box = make_list_box(mouse, {"one", "two", "three"}, 1);

	click(list_box, mouse, {300, 300});

	EXPECT_EQ(list_box.get_selected_index(), 1U);
}

TEST(ListBox, WheelMovesOneRowPerUnitAndKeepsSelectionIndependent) {
	ScriptedMouse mouse;
	auto          list_box = make_list_box(mouse, {"one", "two", "three", "four", "five"}, 0);

	wheel(list_box, mouse, -2.0F);

	EXPECT_FLOAT_EQ(list_box.get_vertical_scroll(), 40.0F);
	EXPECT_EQ(list_box.get_selected_index(), 0U);
}

TEST(ListBox, WheelIsClampedAtBothEnds) {
	ScriptedMouse mouse;
	auto          list_box = make_list_box(mouse, {"one", "two", "three", "four", "five"});

	wheel(list_box, mouse, -100.0F);
	EXPECT_FLOAT_EQ(list_box.get_vertical_scroll(), 40.0F);
	wheel(list_box, mouse, 100.0F);
	EXPECT_FLOAT_EQ(list_box.get_vertical_scroll(), 0.0F);
}

TEST(ListBox, AShortListDoesNotScroll) {
	ScriptedMouse mouse;
	auto          list_box = make_list_box(mouse, {"one", "two"});

	wheel(list_box, mouse, -100.0F);

	EXPECT_FLOAT_EQ(list_box.get_vertical_scroll(), 0.0F);
}

TEST(ListBox, WheelOutsideTheBoxDoesNotScroll) {
	ScriptedMouse mouse;
	auto          list_box = make_list_box(mouse, {"one", "two", "three", "four"});
	mouse.cursor           = {300, 300};
	mouse.wheel            = -1.0F;
	list_box.handle_input({100, 100});

	EXPECT_FLOAT_EQ(list_box.get_vertical_scroll(), 0.0F);
}

TEST(ListBox, ClickingAfterScrollingSelectsTheVisibleRow) {
	ScriptedMouse mouse;
	auto          list_box = make_list_box(mouse, {"one", "two", "three", "four", "five"});

	wheel(list_box, mouse, -2.0F);
	click(list_box, mouse, {100, 80});

	EXPECT_EQ(list_box.get_selected(), "three");
}

TEST(ListBox, ScrollbarExistsOnlyWhenContentOverflows) {
	ScriptedMouse mouse;
	const auto    short_list = make_list_box(mouse, {"one", "two"});
	const auto    long_list  = make_list_box(mouse, {"one", "two", "three", "four"});

	EXPECT_FALSE(short_list.get_scrollbar_track_bounds().has_value());
	EXPECT_FALSE(short_list.get_scrollbar_thumb_bounds().has_value());
	EXPECT_TRUE(long_list.get_scrollbar_track_bounds().has_value());
	EXPECT_TRUE(long_list.get_scrollbar_thumb_bounds().has_value());
}

TEST(ListBox, ScrollbarThumbReflectsTheVisibleFractionAndScroll) {
	ScriptedMouse mouse;
	auto          list_box = make_list_box(mouse, {"one", "two", "three", "four", "five"});

	const auto initial_thumb = list_box.get_scrollbar_thumb_bounds().value();
	wheel(list_box, mouse, -2.0F);
	const auto scrolled_thumb = list_box.get_scrollbar_thumb_bounds().value();

	EXPECT_FLOAT_EQ(initial_thumb.height.value(), 36.0F);
	EXPECT_GT(scrolled_thumb.top().value, initial_thumb.top().value);
	EXPECT_FLOAT_EQ(scrolled_thumb.height.value(), initial_thumb.height.value());
}

TEST(ListBox, ClickingTheScrollbarTrackPagesByOneViewport) {
	ScriptedMouse mouse;
	auto          list_box = make_list_box(mouse, {"one", "two", "three", "four", "five"});

	click(list_box, mouse, {144, 120});

	EXPECT_FLOAT_EQ(list_box.get_vertical_scroll(), 40.0F);
}

TEST(ListBox, DraggingTheThumbContinuesOutsideTheBox) {
	ScriptedMouse mouse;
	auto          list_box = make_list_box(mouse, {"one", "two", "three", "four", "five"});

	mouse.cursor         = {144, 80};
	mouse.left_went_down = true;
	mouse.left_down      = true;
	list_box.handle_input({100, 100});
	mouse.left_went_down = false;
	mouse.cursor         = {300, 400};
	list_box.handle_input({100, 100});

	EXPECT_FLOAT_EQ(list_box.get_vertical_scroll(), 40.0F);

	mouse.left_down = false;
	list_box.handle_input({100, 100});
	EXPECT_FLOAT_EQ(list_box.get_vertical_scroll(), 40.0F);
}

TEST(ListBox, AReleasedButtonEndsScrollbarDragging) {
	ScriptedMouse mouse;
	auto          list_box = make_list_box(mouse, {"one", "two", "three", "four", "five"});

	mouse.cursor         = {144, 80};
	mouse.left_went_down = true;
	mouse.left_down      = true;
	list_box.handle_input({100, 100});
	mouse.left_went_down = false;
	mouse.left_down      = false;
	mouse.cursor         = {144, 120};
	list_box.handle_input({100, 100});
	const auto released_scroll = list_box.get_vertical_scroll();

	mouse.cursor = {144, 80};
	list_box.handle_input({100, 100});

	EXPECT_FLOAT_EQ(list_box.get_vertical_scroll(), released_scroll);
}

TEST(ListBox, AcceptsAChangedPanelSlotAndKeepsTheIndexConsistent) {
	ScriptedMouse mouse;
	auto          component = std::make_shared<Components::Component>(Components::AllComponents{make_list_box(mouse)});
	Opsiamethystos::Graphics::Panel::Panel panel{
		Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{200}, Geometry::Height{100}}};

	ASSERT_TRUE(panel.add(component));
	const auto slot = Geometry::Rectangle{Geometry::Position{20, 10}, Geometry::Width{100}, Geometry::Height{60}};
	ASSERT_TRUE(panel.set_bounds(component->get_id(), slot));

	EXPECT_EQ(std::get<LowLevel::ListBox>(component->get_data()).get_bounds(), slot);
	EXPECT_EQ(panel.find_one_collision_in_area(slot), component->get_id());
}
