#pragma once

#include "opsiamethystos/math/geometry/geometry.hpp"
#include "shared/core/color.hpp"

#include <cstdint>
#include <string_view>

namespace Opsiamethystos {
	namespace Drivers {
		namespace Font {
			using FontId = uint32_t;

			class FontsManager;

			struct TextMeasurement {
					// Width and height are the rendered extents in GUI units. Keeping this
					// value object independent of Raylib lets Text use the same contract in
					// production and deterministic layout tests.
					float width;
					float height;
			};

			// Temporarily selects a managed font for the text APIs used by components.
			// The manager remains the owner; this scope only records a non-owning selection.
			class DefaultFont {
				private:

					FontsManager* previous_manager_;
					FontId        previous_id_;

				public:

					DefaultFont(FontsManager &manager, FontId id);
					~DefaultFont() noexcept;

					DefaultFont(const DefaultFont &)            = delete;
					DefaultFont &operator=(const DefaultFont &) = delete;
			};

			// Measures with the same size clamp and spacing used by draw_text. The view
			// need not be null-terminated. Without a DefaultFont scope, this uses Raylib's
			// initialized default font for backwards-compatible callers.
			[[nodiscard]] TextMeasurement measure_text(std::string_view text, int32_t font_size);

			// Draws through the active FontsManager when a DefaultFont scope exists;
			// otherwise it uses Raylib's default font.
			void draw_text(std::string_view                text,
						   const Math::Geometry::Position &position,
						   int32_t                         font_size,
						   const KShared::Colors::Color   &color);
		} // namespace Font
	} // namespace Drivers
} // namespace Opsiamethystos
