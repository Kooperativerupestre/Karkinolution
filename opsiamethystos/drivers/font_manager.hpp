#pragma once

#include "opsiamethystos/drivers/font.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"
#include "shared/core/color.hpp"

#include <cstdint>
#include <filesystem>
#include <functional>
#include <span>
#include <string_view>
#include <unordered_map>

namespace Opsiamethystos::Drivers::Font {
	// The backend keeps Raylib out of the public font-management interface. Tests can
	// replace it with deterministic callbacks and observe ownership without a window.
	struct FontBackend {
			using Handle = uintptr_t;

			std::function<Handle(const std::filesystem::path &, std::span<const int32_t>, int32_t)> load;
			std::function<void(Handle)>                                                    unload;
			std::function<TextMeasurement(Handle, std::string_view, int32_t, float)>       measure;
			std::function<void(Handle,
							   std::string_view,
							   const Math::Geometry::Position &,
							   int32_t,
							   float,
							   const KShared::Colors::Color &)>
				draw;
	};

	[[nodiscard]] FontBackend raylib_backend();

	// Owns loaded fonts and their backend handles. A manager does not expose Raylib
	// objects: callers use FontId for measurement and drawing, and destruction unloads
	// every remaining font before the manager's backend is destroyed.
	class FontsManager {
			struct LoadedFont {
					std::filesystem::path path;
					FontBackend::Handle   handle;
			};

			FontBackend                            backend_;
			std::unordered_map<FontId, LoadedFont> fonts_;
			FontId                                 next_id_ = 1;

			[[nodiscard]] const LoadedFont &get_loaded(FontId id) const;

		public:

			explicit FontsManager(FontBackend backend = raylib_backend());
			FontsManager(const FontsManager &)            = delete;
			FontsManager &operator=(const FontsManager &) = delete;

			~FontsManager() noexcept;

			[[nodiscard]] FontId load(const std::filesystem::path &path,
								  std::span<const int32_t> codepoints = {},
								  int32_t font_size = 32);
			void                 unload(FontId id);

			[[nodiscard]] bool contains(FontId id) const noexcept;

			[[nodiscard]] TextMeasurement
			measure(FontId id, std::string_view text, int32_t font_size, float spacing = 1.0F) const;

			void draw(FontId                          id,
					  std::string_view                text,
					  const Math::Geometry::Position &position,
					  int32_t                         font_size,
					  float                           spacing,
					  const KShared::Colors::Color   &color) const;

			[[nodiscard]] std::size_t loaded_count() const noexcept {
				return fonts_.size();
			}
	};
} // namespace Opsiamethystos::Drivers::Font
