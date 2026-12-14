#include "opsiamethystos/drivers/font_manager.hpp"

#include "opsiamethystos/graphics/panel/colors.hpp"

#include <cmath>
#include <limits>
#include <raylib.h>
#include <stdexcept>
#include <string>
#include <utility>

namespace Opsiamethystos::Drivers::Font {
	namespace {
		FontBackend::Handle load_raylib_font(const std::filesystem::path   &path,
											 const std::span<const int32_t> codepoints,
											 const int32_t                  font_size) {
			const auto codepoint_count = static_cast<int>(codepoints.size());
			auto* font = new ::Font(LoadFontEx(path.string().c_str(), font_size, codepoints.data(), codepoint_count));
			if (font->texture.id == 0) {
				delete font;
				return 0;
			}
			return reinterpret_cast<FontBackend::Handle>(font);
		}

		void unload_raylib_font(const FontBackend::Handle handle) {
			auto* font = reinterpret_cast<::Font*>(handle);
			UnloadFont(*font);
			delete font;
		}

		TextMeasurement measure_raylib_font(const FontBackend::Handle handle,
											const std::string_view    text,
											const int32_t             font_size,
											const float               spacing) {
			const auto*       font = reinterpret_cast<const ::Font*>(handle);
			const std::string terminated{text};
			const auto measured = MeasureTextEx(*font, terminated.c_str(), static_cast<float>(font_size), spacing);
			return {.width = measured.x, .height = measured.y};
		}

		void draw_raylib_font(const FontBackend::Handle       handle,
							  const std::string_view          text,
							  const Math::Geometry::Position &position,
							  const int32_t                   font_size,
							  const float                     spacing,
							  const KShared::Colors::Color   &color) {
			const auto*       font = reinterpret_cast<const ::Font*>(handle);
			const std::string terminated{text};
			DrawTextEx(*font,
					   terminated.c_str(),
					   Vector2{position.x, position.y},
					   static_cast<float>(font_size),
					   spacing,
					   Graphics::Panel::Colors::translate(color));
		}
	} // namespace

	FontBackend raylib_backend() {
		return FontBackend{.load    = load_raylib_font,
						   .unload  = unload_raylib_font,
						   .measure = measure_raylib_font,
						   .draw    = draw_raylib_font};
	}

	FontsManager::FontsManager(FontBackend backend)
		: backend_(std::move(backend)) {
		if (!backend_.load || !backend_.unload || !backend_.measure || !backend_.draw) {
			throw std::invalid_argument("FontsManager needs a complete FontBackend");
		}
	}

	FontsManager::~FontsManager() noexcept {
		for (const auto &[id, font] : fonts_) {
			backend_.unload(font.handle);
		}
	}

	FontId FontsManager::load(const std::filesystem::path   &path,
							  const std::span<const int32_t> codepoints,
							  const int32_t                  font_size) {
		if (path.empty()) {
			throw std::invalid_argument("FontsManager cannot load an empty path");
		}
		if (font_size <= 0) {
			throw std::invalid_argument("FontsManager received an invalid font size");
		}
		if (codepoints.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
			throw std::invalid_argument("FontsManager received too many codepoints");
		}
		for (const auto codepoint : codepoints) {
			if (codepoint < 0 || codepoint > 0x10FFFF || (codepoint >= 0xD800 && codepoint <= 0xDFFF)) {
				throw std::invalid_argument("FontsManager received an invalid Unicode codepoint");
			}
		}
		if (next_id_ == std::numeric_limits<FontId>::max()) {
			throw std::overflow_error("FontsManager ran out of font ids");
		}

		const auto handle = backend_.load(path, codepoints, font_size);
		if (handle == 0) {
			throw std::runtime_error("FontsManager failed to load font: " + path.string());
		}

		const FontId id = next_id_++;
		fonts_.emplace(id, LoadedFont{.path = path, .handle = handle});
		return id;
	}

	const FontsManager::LoadedFont &FontsManager::get_loaded(const FontId id) const {
		const auto found = fonts_.find(id);
		if (found == fonts_.end()) {
			throw std::invalid_argument("FontsManager received an unknown font id");
		}
		return found->second;
	}

	void FontsManager::unload(const FontId id) {
		const auto found = fonts_.find(id);
		if (found == fonts_.end()) {
			throw std::invalid_argument("FontsManager cannot unload an unknown font id");
		}
		backend_.unload(found->second.handle);
		fonts_.erase(found);
	}

	bool FontsManager::contains(const FontId id) const noexcept {
		return fonts_.contains(id);
	}

	TextMeasurement FontsManager::measure(const FontId           id,
										  const std::string_view text,
										  const int32_t          font_size,
										  const float            spacing) const {
		if (font_size <= 0 || !std::isfinite(spacing)) {
			throw std::invalid_argument("FontsManager received invalid text geometry");
		}
		return backend_.measure(get_loaded(id).handle, text, font_size, spacing);
	}

	void FontsManager::draw(const FontId                    id,
							const std::string_view          text,
							const Math::Geometry::Position &position,
							const int32_t                   font_size,
							const float                     spacing,
							const KShared::Colors::Color   &color) const {
		if (font_size <= 0 || !std::isfinite(spacing)) {
			throw std::invalid_argument("FontsManager received invalid text geometry");
		}
		backend_.draw(get_loaded(id).handle, text, position, font_size, spacing, color);
	}
} // namespace Opsiamethystos::Drivers::Font
