#include "opsiamethystos/graphics/panel/components/medium_level/console.hpp"

#include "opsiamethystos/graphics/renderer/renderer.hpp"
#include "shared/core/color.hpp"

#include <utility>

namespace Opsiamethystos::Graphics::Panel::Components::MediumLevel {
	Console::Console(const Math::Geometry::Rectangle &bounds)
		: bounds_(bounds) {}

	void Console::append_line(std::string line) {
		lines_.push_back(std::move(line));
	}

	bool Console::set_slot(const Math::Geometry::Rectangle &slot) noexcept {
		bounds_ = slot;
		return true;
	}

	void Console::draw() const {
		draw({0, 0});
	}

	void Console::draw(const Math::Geometry::Position &origin) const {
		float y = bounds_.top().value + origin.y;
		for (const auto &line : lines_) {
			Renderer::draw_simple_text(line,
									   {bounds_.left().value + origin.x, y},
									   KShared::Math::LV::CT::GreaterThanZeroValue<int>{FONT_SIZE},
									   KShared::Colors::Presets::Black);
			y += static_cast<float>(FONT_SIZE);
		}
	}
} // namespace Opsiamethystos::Graphics::Panel::Components::MediumLevel
