#pragma once

#include "opsiamethystos/graphics/panel/components/base_component.hpp"
#include "opsiamethystos/graphics/panel/components/identity.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace Opsiamethystos::Graphics::Panel::Components::MediumLevel {
	// Console is a main-thread-only component because its drawing uses Raylib.
	class Console : public BaseComponent<ComponentType::CONSOLE> {
		private:

			Math::Geometry::Rectangle bounds_;
			std::vector<std::string>  lines_;

		public:

			static constexpr int FONT_SIZE = 20;

			explicit Console(const Math::Geometry::Rectangle &bounds);

			[[nodiscard]] Math::Geometry::Rectangle get_bounds() const noexcept {
				return bounds_;
			}

			[[nodiscard]] const std::vector<std::string> &get_lines() const noexcept {
				return lines_;
			}

			[[nodiscard]] std::size_t line_count() const noexcept {
				return lines_.size();
			}

			[[nodiscard]] std::size_t visible_line_count() const noexcept;

			void append_line(std::string line);

			bool set_slot(const Math::Geometry::Rectangle &slot) noexcept;

			void draw() const;
			void draw(const Math::Geometry::Position &origin) const;
	};
} // namespace Opsiamethystos::Graphics::Panel::Components::MediumLevel
