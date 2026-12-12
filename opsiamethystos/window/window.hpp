#pragma once

#include "shared/core/color.hpp"

#include <cstdint>
#include <string>

namespace Opsiamethystos {
	namespace Window {
		class Window {


			private:


				bool window_should_close() const;


				uint64_t               width, height;
				std::string            title;
				KShared::Colors::Color background_color;


				void begin_drawing() const;
				void end_drawing() const;
				void set_fps() const;
				void clear_background() const;

			public:

				Window(uint64_t width, uint64_t height, std::string title, KShared::Colors::Color background_color);
				bool should_run() const;


				void run() const;
				void end() const;
				void close() const;
				~Window();
		};
	} // namespace Window
} // namespace Opsiamethystos