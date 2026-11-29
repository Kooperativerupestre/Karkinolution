#include "opsiamethystos/graphics/panel/components/low_level/rectangle.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"
#include "shared/core/color.hpp"

#include <opsiamethystos/graphics/panel/components/panel.hpp>

void Opsiamethystos::Graphics::Panel::Components::Panel::draw_bounds(Math::Geometry::Thickness thickness) const {
	form_.draw_bounds(thickness);
}

void Opsiamethystos::Graphics::Panel::Components::Panel::fill_background(const KShared::Colors::Color &color) const {
	LowLevel::Rectangle{form_.get_bounds(), color}.draw();
}