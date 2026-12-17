#include "opsiamethystos/math/geometry/geometry.hpp"

#include <opsiamethystos/graphics/panel/colors.hpp>
#include <opsiamethystos/graphics/panel/components/low_level/rectangle.hpp>
#include <opsiamethystos/graphics/renderer/renderer.hpp>

namespace Opsiamethystos::Graphics::Panel::Components {

	LowLevel::Rectangle::Rectangle(const Opsiamethystos::Math::Geometry::Rectangle &bounds,
								   const KShared::Colors::Color                    &color)
		: bounds_(bounds)
		, color(color) {}

	void LowLevel::Rectangle::draw() const {
		draw({0, 0});
	}

	void LowLevel::Rectangle::draw(const Math::Geometry::Position &origin) const {

		Renderer::draw_rectangle(Math::Geometry::Rectangle{bounds_.position + origin, bounds_.width, bounds_.height},
								 color);
	}

	void LowLevel::Rectangle::draw_bounds(Opsiamethystos::Math::Geometry::Thickness thickness) const {
		Renderer::draw_rectangle_lines(bounds_, thickness, color);
	}

} // namespace Opsiamethystos::Graphics::Panel::Components
