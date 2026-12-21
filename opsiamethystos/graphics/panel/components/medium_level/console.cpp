#include "opsiamethystos/graphics/panel/components/medium_level/console.hpp"

#include "opsiamethystos/graphics/renderer/renderer.hpp"
#include "shared/core/color.hpp"

#include <cmath>
#include <utility>

namespace Opsiamethystos::Graphics::Panel::Components::MediumLevel {
	Console::Console(const Math::Geometry::Rectangle &bounds)
		: bounds_(bounds) {}

	void Console::append_line(std::string line) {
		lines_.push_back(std::move(line));
	}

	std::size_t Console::visible_line_count() const noexcept {
		if (lines_.empty()) {
			return 0;
		}

		// Count a partially visible final row; the scissor clips its glyph to the box.
		const double visible_rows = std::ceil(bounds_.height.value() / static_cast<double>(FONT_SIZE));
		if (visible_rows >= static_cast<double>(lines_.size())) {
			return lines_.size();
		}
		return static_cast<std::size_t>(visible_rows);
	}

	bool Console::set_slot(const Math::Geometry::Rectangle &slot) noexcept {
		bounds_ = slot;
		return true;
	}

	void Console::draw() const {
		draw({0, 0});
	}

	void Console::draw(const Math::Geometry::Position &origin) const {
		const Math::Geometry::Rectangle   clip_bounds{bounds_.position + origin, bounds_.width, bounds_.height};
		const Graphics::Renderer::Scissor scissor{clip_bounds};
		float                             y             = clip_bounds.top().value;
		const auto                        visible_lines = visible_line_count();
		for (std::size_t index = 0; index < visible_lines; ++index) {
			const auto &line = lines_[index];
			Renderer::draw_simple_text(line,
									   {clip_bounds.left().value, y},
									   KShared::Math::LV::CT::GreaterThanZeroValue<int>{FONT_SIZE},
									   KShared::Colors::Presets::Black);
			y += static_cast<float>(FONT_SIZE);
		}
	}
} // namespace Opsiamethystos::Graphics::Panel::Components::MediumLevel
