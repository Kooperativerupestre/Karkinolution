#include "opsiamethystos/graphics/panel/tabs_manager.hpp"

#include "opsiamethystos/error.hpp"
#include "opsiamethystos/graphics/renderer/renderer.hpp"

#include <format>
#include <utility>

namespace Opsiamethystos::Graphics::Panel {

	void TabsManager::switch_current_panel(const std::size_t index) {
		if (index >= panels_.size()) {
			throw OpsiamethystosError{std::format("Cannot switch to nonexistent panel index: {}", index)};
		}

		current_panel_index_ = index;
	}

	void TabsManager::rebuild_tabs_layout() {
		std::vector<Layout::Child> children;
		children.reserve(tab_buttons_.size());

		const auto tab_width =
			static_cast<double>(tabs_bounds_.width.value()) / static_cast<double>(tab_buttons_.size());
		for (const auto &button : tab_buttons_) {
			children.push_back(Layout::fixed(tab_width, button));
		}

		tabs_panel_.set_layout(Layout::row(std::move(children)));
	}

	void TabsManager::add_tab_button(std::string title, const std::size_t index) {
		// Button styling is supplied once to the manager and copied to every tab.
		// Per-button styles would make the tab bar a collection of unrelated controls
		// instead of one uniform navigation control.
		const auto button = std::make_shared<Components::Component>(
			RectangleButton{Math::Geometry::Rectangle{{0, 0}, Math::Geometry::Width{1}, Math::Geometry::Height{1}},
							[this, index] {
								switch_current_panel(index);
							},
							tab_style_,
							std::move(title),
							tab_label_color_,
							tab_font_size_});

		tab_buttons_.push_back(button);
		if (!tabs_panel_.add(button)) {
			throw OpsiamethystosError{"Failed to add a tab button to the internal tabs panel"};
		}

		rebuild_tabs_layout();
	}

	TabsManager::TabsManager(Panel                          &&first_panel,
							 const Math::Geometry::Rectangle &tabs_bounds,
							 std::string                      first_title,
							 ButtonStyles                     tab_style,
							 KShared::Colors::Color           tab_label_color,
							 GreaterThanZeroValue<int>        tab_font_size,
							 Math::Geometry::Thickness        selected_tab_outline_thickness)
		: tabs_panel_(tabs_bounds)
		, tabs_bounds_(tabs_bounds)
		, tab_style_(std::move(tab_style))
		, tab_label_color_(std::move(tab_label_color))
		, tab_font_size_(tab_font_size)
		, selected_tab_outline_thickness_(selected_tab_outline_thickness) {
		// At least one panel is required so get_current_panel() and the first tab
		// always refer to a valid object. The first added panel is active by design.
		panels_.push_back(std::make_unique<Panel>(std::move(first_panel)));
		add_tab_button(std::move(first_title), 0);
	}

	void TabsManager::add(Panel &&new_panel, std::string title) {
		const auto index = panels_.size();
		panels_.push_back(std::make_unique<Panel>(std::move(new_panel)));
		add_tab_button(std::move(title), index);
	}

	std::size_t TabsManager::size() const noexcept {
		return panels_.size();
	}

	std::size_t TabsManager::get_current_panel_index() const noexcept {
		return current_panel_index_;
	}

	Panel &TabsManager::get_current_panel() {
		return *panels_[current_panel_index_];
	}

	const Panel &TabsManager::get_current_panel() const {
		return *panels_[current_panel_index_];
	}

	std::expected<LayoutReport, LayoutError> TabsManager::update() {
		const auto tabs_layout = tabs_panel_.update();
		if (!tabs_layout) {
			return std::unexpected(tabs_layout.error());
		}

		const auto panel_layout = get_current_panel().update();
		if (!panel_layout) {
			return std::unexpected(panel_layout.error());
		}

		return LayoutReport{.applied    = tabs_layout->applied || panel_layout->applied,
							.overflowed = tabs_layout->overflowed || panel_layout->overflowed};
	}

	void TabsManager::draw() const {
		tabs_panel_.draw();
		const auto &active_button = std::get<RectangleButton>(tab_buttons_[current_panel_index_]->get_data());
		// Button bounds are panel-local and center-based; match Panel::draw() by
		// translating them to parent coordinates before sending them to Render.
		auto outline_bounds = active_button.get_bounds();
		outline_bounds.position += tabs_panel_.origin();
		Renderer::draw_rectangle_lines(outline_bounds,
									   selected_tab_outline_thickness_,
									   tab_style_.get(Components::LowLevel::Button::ButtonStates::PRESSED));
		get_current_panel().draw();
	}

} // namespace Opsiamethystos::Graphics::Panel
