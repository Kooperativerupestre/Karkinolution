#pragma once

#include "app/aliases.hpp"
#include "app/world_environment.hpp"

#include <memory>
#include <string>
#include <vector>

namespace KApp::Tabs::Creating {

	class CreatingTabViewer {
		private:

			WorldEnvironment          &environment_;
			std::shared_ptr<Component> name_input_component_;
			std::shared_ptr<Component> gender_box_component_;
			std::shared_ptr<Component> species_box_component_;
			std::shared_ptr<Component> x_input_component_;
			std::shared_ptr<Component> y_input_component_;
			std::shared_ptr<Component> make_creature_button_component_;

			static std::shared_ptr<Component> make_text_input(std::string placeholder);
			static std::shared_ptr<Component> make_drop_box(float height, std::vector<std::string> options);
			void                              create_creature_from_inputs();

		public:

			explicit CreatingTabViewer(WorldEnvironment &environment);

			[[nodiscard]] Panel create_panel() const;
	};

} // namespace KApp::Tabs::Creating
