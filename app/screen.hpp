#pragma once

#include "opsiamethystos/graphics/panel/components/component.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/text.hpp"
#include "opsiamethystos/graphics/panel/panel.hpp"

#include <memory>

namespace KarkinolutionView {
	namespace Screen {
		class State {
			public:

				bool connected = false;
		};

		class StateView {
			private:

				const State                                                            &state_;
				std::shared_ptr<Opsiamethystos::Graphics::Panel::Components::Component> component_;
				Opsiamethystos::Graphics::Panel::Components::LowLevel::Text             fallback_status_{
                    Opsiamethystos::Math::Geometry::Rectangle{Opsiamethystos::Math::Geometry::Position{110, 320},
                                                              Opsiamethystos::Math::Geometry::Width{140},
                                                              Opsiamethystos::Math::Geometry::Height{40}},
                    "Disconnected",
                    KShared::Colors::Presets::DarkGray,
                    20};

			public:

				explicit StateView(const State &state);
				StateView(const State &state, Opsiamethystos::Graphics::Panel::Panel &panel);

				void register_panel(Opsiamethystos::Graphics::Panel::Panel &panel);
				void sync();
				void draw();
		};
	} // namespace Screen
} // namespace KarkinolutionView