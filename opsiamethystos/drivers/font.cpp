#include "opsiamethystos/drivers/font.hpp"

#include "opsiamethystos/drivers/font_manager.hpp"
#include "opsiamethystos/graphics/panel/colors.hpp"
#include "raylib.h"

#include <algorithm>
#include <stdexcept>
#include <string>

namespace Opsiamethystos {
	namespace Drivers {
		namespace Font {
			namespace {
				constexpr int default_font_size = 10;

				FontsManager* active_manager = nullptr;
				FontId        active_font_id = 0;

				[[nodiscard]] int effective_font_size(const int font_size) {
					return std::max(font_size, default_font_size);
				}

				[[nodiscard]] float effective_spacing(const int font_size) {
					return static_cast<float>(effective_font_size(font_size) / default_font_size);
				}
			} // namespace

			DefaultFont::DefaultFont(FontsManager &manager, const FontId id)
				: previous_manager_(active_manager)
				, previous_id_(active_font_id) {
				if (!manager.contains(id)) {
					throw std::invalid_argument("DefaultFont received an unknown font id");
				}
				active_manager = &manager;
				active_font_id = id;
			}

			DefaultFont::~DefaultFont() noexcept {
				active_manager = previous_manager_;
				active_font_id = previous_id_;
			}

			TextMeasurement measure_text(const std::string_view text, const int32_t font_size) {
				const int         draw_font_size = effective_font_size(font_size);
				const float       spacing        = effective_spacing(font_size);
				const std::string terminated_text{text};
				if (active_manager != nullptr) {
					return active_manager->measure(active_font_id, text, draw_font_size, spacing);
				}

				const auto measured = MeasureTextEx(GetFontDefault(),
													terminated_text.c_str(),
													static_cast<float>(draw_font_size),
													spacing);

				return {.width = measured.x, .height = measured.y};
			}

			void draw_text(const std::string_view          text,
						   const Math::Geometry::Position &position,
						   const int32_t                   font_size,
						   const KShared::Colors::Color   &color) {
				const int   draw_font_size = effective_font_size(font_size);
				const float spacing        = effective_spacing(font_size);
				if (active_manager != nullptr) {
					active_manager->draw(active_font_id, text, position, draw_font_size, spacing, color);
					return;
				}

				const std::string terminated_text{text};
				DrawText(terminated_text.c_str(),
						 position.x,
						 position.y,
						 draw_font_size,
						 Graphics::Panel::Colors::translate(color));
			}
		} // namespace Font
	} // namespace Drivers
} // namespace Opsiamethystos
