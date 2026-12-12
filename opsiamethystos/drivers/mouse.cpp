#include "opsiamethystos/math/geometry/geometry.hpp"
#include "raylib.h"
#include "shared/functional/unreachable_or_throw.hpp"

#include <opsiamethystos/drivers/mouse.hpp>
#include <utility>

using KMouseButton = Opsiamethystos::Drivers::Mouse::Buttons;

namespace Opsiamethystos {
	namespace Drivers {
		constexpr MouseButton button_mouse_to_raylib(KMouseButton button) {
			switch (button) {
				case KMouseButton::LEFT:
					return MOUSE_BUTTON_LEFT;

				case KMouseButton::MIDDLE:
					return MOUSE_BUTTON_MIDDLE;

				case KMouseButton::RIGHT:
					return MOUSE_BUTTON_RIGHT;
			}

			std::unreachable();
		}

		Math::Geometry::Position Mouse::get_cursor_position() {
			const auto p = GetMousePosition();
			return {p.x, p.y};
		}

		bool Mouse::is_cursor_inside(const Math::Geometry::Position  &cursor_position,
									 const Math::Geometry::Rectangle &rectangle) {
			return Math::Geometry::can_contain(rectangle, cursor_position);
		}

		bool Mouse::is_cursor_inside(const Math::Geometry::Position &cursor_position,
									 const Math::Geometry::Circle   &circle) {
			return Math::Geometry::can_contain(circle, cursor_position);
		}

		bool Mouse::is_cursor_inside(const Math::Geometry::Rectangle &rectangle) {
			return is_cursor_inside(get_cursor_position(), rectangle);
		}

		bool Mouse::is_cursor_inside(const Math::Geometry::Circle &circle) {
			return is_cursor_inside(get_cursor_position(), circle);
		}

		bool Mouse::is_pressed(KMouseButton button) {
			return IsMouseButtonDown(button_mouse_to_raylib(button));
		}

		bool Mouse::is_not_pressed(KMouseButton button) {
			return IsMouseButtonUp(button_mouse_to_raylib(button));
		}

		bool Mouse::was_released(KMouseButton button) {
			return IsMouseButtonReleased(button_mouse_to_raylib(button));
		}

		bool Mouse::was_pressed(KMouseButton button) {
			return IsMouseButtonPressed(button_mouse_to_raylib(button));
		}

		Mouse::Source Mouse::raylib_source() {
			// is_pressed asks Raylib whether the button is held (IsMouseButtonDown), which is what
			// Source::is_down means, despite the name.
			return Source{.cursor_position = get_cursor_position,
						  .was_pressed     = was_pressed,
						  .is_down         = is_pressed,
						  .wheel_move      = GetMouseWheelMove};
		}

		Mouse::ButtonEvents Mouse::get_button_event(KMouseButton button) {
			if (was_released(button)) {
				return ButtonEvents::WAS_RELEASED;
			} else if (was_pressed(button)) {
				return ButtonEvents::WAS_PRESSED;
			} else if (is_pressed(button)) {
				return ButtonEvents::IS_PRESSED;
			} else if (is_not_pressed(button)) {
				return ButtonEvents::IS_NOT_PRESSED;
			}
			KShared::Functional::unreachable_or_throw("Invalid state of a button event");
		}

	} // namespace Drivers
} // namespace Opsiamethystos
