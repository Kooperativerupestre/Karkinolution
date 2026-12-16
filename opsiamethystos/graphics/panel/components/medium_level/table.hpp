#pragma once

#include "opsiamethystos/graphics/panel/components/base_component.hpp"
#include "opsiamethystos/graphics/panel/components/identity.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"
#include "shared/core/color.hpp"
#include "shared/math/stats/compile_values.hpp"

#include <string>
#include <vector>

namespace Opsiamethystos::Graphics::Panel::Components::MediumLevel {
	// A read-only table whose data is supplied and updated by its owning application.
	class Table : public BaseComponent<ComponentType::TABLE> {
		private:

			Math::Geometry::Rectangle             bounds_;
			const Math::Geometry::Height          row_height_;
			const GreaterThanZeroValue<int>       font_size_;
			std::vector<std::string>              headers_;
			std::vector<std::vector<std::string>> rows_;

			// Validate all rows before a replacement so malformed data cannot leave a partial table.
			void validate_rows(const std::vector<std::vector<std::string>> &rows) const;
			// Draw one clipped cell so long values cannot paint over a neighbouring column.
			void draw_cell(const std::string               &text,
						   const Math::Geometry::Rectangle &cell_bounds,
						   const Math::Geometry::Position  &origin,
						   const KShared::Colors::Color    &fill,
						   const KShared::Colors::Color    &text_color) const;

		public:

			const KShared::Colors::Color header_color;
			const KShared::Colors::Color cell_color;
			const KShared::Colors::Color border_color;
			const KShared::Colors::Color text_color;

			// Construction requires the column schema up front so every row has a stable cell count.
			Table(const Math::Geometry::Rectangle      &bounds,
				  std::vector<std::string>              headers,
				  std::vector<std::vector<std::string>> rows,
				  Math::Geometry::Height                row_height   = Math::Geometry::Height{36},
				  GreaterThanZeroValue<int>             font_size    = GreaterThanZeroValue<int>{20},
				  const KShared::Colors::Color         &header_color = KShared::Colors::Presets::Navy,
				  const KShared::Colors::Color         &cell_color   = KShared::Colors::Presets::White,
				  const KShared::Colors::Color         &border_color = KShared::Colors::Presets::Gray,
				  const KShared::Colors::Color         &text_color   = KShared::Colors::Presets::Black);

			// The table's stable outer rectangle is used by the panel's spatial index.
			[[nodiscard]] Math::Geometry::Rectangle get_bounds() const noexcept;
			// Replacing data from the application keeps end-user cells read-only.
			void set_rows(std::vector<std::vector<std::string>> rows);
			// Read access lets the application inspect the current view data without bypassing validation.
			[[nodiscard]] const std::vector<std::string> &headers() const noexcept;
			// Read access lets clipboard and view integrations use exactly the displayed values.
			[[nodiscard]] const std::vector<std::vector<std::string>> &rows() const noexcept;
			// Tables resize with their panel slot while retaining fixed row height and schema.
			bool set_slot(const Math::Geometry::Rectangle &slot) noexcept;
			// The no-origin overload gives standalone callers the same rendering path as Panel.
			void draw() const;
			// The panel origin is applied only while drawing so indexed geometry remains local.
			void draw(const Math::Geometry::Position &origin) const;
	};
} // namespace Opsiamethystos::Graphics::Panel::Components::MediumLevel
