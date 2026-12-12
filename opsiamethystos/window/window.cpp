#include "opsiamethystos/graphics/panel/colors.hpp"

#include <opsiamethystos/window/window.hpp>
#include <raylib.h>
#include <utility>

namespace Opsiamethystos {
	namespace Window {
		bool Window::window_should_close() const {
			return WindowShouldClose();
		}

		void Window::begin_drawing() const {
			BeginDrawing();
		}

		void Window::end_drawing() const {
			EndDrawing();
		}

		void Window::clear_background() const {
			ClearBackground(Graphics::Panel::Colors::translate(background_color));
		}

		Window::~Window() {
			CloseWindow();
		}

		void Window::set_fps() const {
			SetTargetFPS(60);
		}

		Window::Window(uint64_t width, uint64_t height, std::string title, KShared::Colors::Color background_color)
			: width(width)
			, height(height)
			, title(std::move(title))
			, background_color(std::move(background_color)) {
			InitWindow(width, height, title.c_str());
			set_fps();
		}

		void Window::run() const {
			begin_drawing();
			clear_background();
		}

		void Window::end() const {
			end_drawing();
		}

		void Window::close() const {
			CloseWindow();
		}

		bool Window::should_run() const {
			return !window_should_close();
		}
	} // namespace Window
} // namespace Opsiamethystos