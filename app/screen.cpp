
#include <app/screen.hpp>
#include <stdexcept>

KarkinolutionView::Screen::StateView::StateView(const State &state)
	: state_(state) {}

KarkinolutionView::Screen::StateView::StateView(const State &state, Opsiamethystos::Graphics::Panel::Panel &panel)
	: state_(state) {
	register_panel(panel);
}

void KarkinolutionView::Screen::StateView::register_panel(Opsiamethystos::Graphics::Panel::Panel &panel) {
	if (component_) {
		return;
	}

	component_ = std::make_shared<Opsiamethystos::Graphics::Panel::Components::Component>(
		Opsiamethystos::Graphics::Panel::Components::AllComponents{
			Opsiamethystos::Graphics::Panel::Components::LowLevel::Text{
				Opsiamethystos::Math::Geometry::Rectangle{Opsiamethystos::Math::Geometry::Position{-290, 95},
														  Opsiamethystos::Math::Geometry::Width{140},
														  Opsiamethystos::Math::Geometry::Height{40}},
				state_.connected ? "Connected" : "Disconnected",
				KShared::Colors::Presets::DarkGray,
				20}});

	if (!panel.add(component_)) {
		throw std::runtime_error("Failed to add connection status text to panel");
	}
}

void KarkinolutionView::Screen::StateView::sync() {
	const std::string target = state_.connected ? "Connected" : "Disconnected";
	if (component_) {
		auto &text = std::get<Opsiamethystos::Graphics::Panel::Components::LowLevel::Text>(component_->get_data());
		if (text.get_text() != target) {
			text.set_text(target);
		}
	} else {
		if (fallback_status_.get_text() != target) {
			fallback_status_.set_text(target);
		}
	}
}

void KarkinolutionView::Screen::StateView::draw() {
	sync();
	if (!component_) {
		fallback_status_.draw();
	}
}
