#include "app/tabs/creating/creating_tab_viewer.hpp"

#include "app/logger.hpp"
#include "app/synchronizer.hpp"
#include "app/tabs/creating/input_dispatcher.hpp"
#include "app/theme.hpp"
#include "opsiamethystos/drivers/keyboard.hpp"
#include "opsiamethystos/drivers/mouse.hpp"
#include "opsiamethystos/graphics/panel/components/component.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/button.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/drop_box.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/text_input.hpp"
#include "opsiamethystos/graphics/panel/layout/layout.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"

#include <format>
#include <magic_enum/magic_enum.hpp>
#include <stdexcept>
#include <utility>

namespace KApp::Tabs::Creating {

	std::shared_ptr<Component> CreatingTabViewer::make_text_input(std::string placeholder) {
		TextInput input{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, 180, 40},
						Theme::surface_recessed,
						Theme::text_primary,
						24,
						Opsiamethystos::Drivers::Keyboard::raylib_source(),
						Opsiamethystos::Drivers::Mouse::raylib_source()};
		input.set_placeholder(std::move(placeholder));
		return std::make_shared<Component>(std::move(input));
	}

	std::shared_ptr<Component> CreatingTabViewer::make_drop_box(const float height, std::vector<std::string> options) {
		using DropBox = Opsiamethystos::Graphics::Panel::Components::LowLevel::DropBox;
		return std::make_shared<Component>(
			DropBox{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, 180.0F, height},
					std::move(options),
					0,
					40,
					24,
					Theme::surface_recessed,
					Theme::text_primary,
					Theme::selection_bg,
					Theme::surface_hover,
					Theme::scrollbar,
					Opsiamethystos::Drivers::Mouse::raylib_source(),
					Opsiamethystos::Drivers::Keyboard::raylib_source()});
	}

	void CreatingTabViewer::create_creature_from_inputs() {
		using DropBox = Opsiamethystos::Graphics::Panel::Components::LowLevel::DropBox;

		std::string       entered_name     = std::get<TextInput>(name_input_component_->get_data()).extract_input();
		const std::string selected_gender  = std::get<DropBox>(gender_box_component_->get_data()).extract_input();
		const std::string selected_species = std::get<DropBox>(species_box_component_->get_data()).extract_input();
		const auto        x_text           = std::get<TextInput>(x_input_component_->get_data()).extract_input();
		const auto        y_text           = std::get<TextInput>(y_input_component_->get_data()).extract_input();

		environment_.throw_if_no_connected("To make a creature, the environment should be connected");

		auto current_world = environment_.take_current_world();
		if (!current_world) {
			throw std::runtime_error("No current world is selected");
		}
		const auto created = InputDispatcher::make_creature(environment_,
															current_world->get(),
															selected_gender,
															selected_species,
															entered_name,
															x_text,
															y_text);
		if (created) {
			app_logger.log<LogLevel::Info>(
				std::format("Created creature: name={}, gender={}, species={}, position=({}, {})",
							created->name,
							magic_enum::enum_name(created->gender),
							magic_enum::enum_name(created->specie),
							created->position.x,
							created->position.y));
		} else {
			app_logger.log<LogLevel::Info>("Could not create creature");
		}
	}

	CreatingTabViewer::CreatingTabViewer(WorldEnvironment &environment)
		: environment_(environment)
		, name_input_component_(make_text_input("Name"))
		// Random maps to std::nullopt so the server chooses the creature's gender.
		, gender_box_component_(make_drop_box(200.0F, {"Male", "Female", "Random"}))
		// Random maps to std::nullopt so the server chooses the creature's species.
		, species_box_component_(make_drop_box(260.0F, {"Crab", "Fish", "Crocodile", "Hippopotamus", "Random"}))
		, x_input_component_(make_text_input("X"))
		, y_input_component_(make_text_input("Y"))
		, make_creature_button_component_(std::make_shared<Component>(
			  Button{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, 160, 100},
					 [this]() {
						 create_creature_from_inputs();
					 },
					 Theme::button_styles(),
					 "Make creature",
					 Theme::text_primary,
					 24})) {}

	Panel CreatingTabViewer::create_panel() const {
		Panel panel{Math::Geometry::Rectangle{Math::Geometry::Position{700, 500},
											  Math::Geometry::Width{1400},
											  Math::Geometry::Height{800}}};
		add_to_panel(panel, name_input_component_, "creature name input", "Creating");
		add_to_panel(panel, gender_box_component_, "gender dropbox", "Creating");
		add_to_panel(panel, species_box_component_, "species dropbox", "Creating");
		add_to_panel(panel, x_input_component_, "x coordinate input", "Creating");
		add_to_panel(panel, y_input_component_, "y coordinate input", "Creating");
		add_to_panel(panel, make_creature_button_component_, "make creature button", "Creating");

		namespace Layout = Opsiamethystos::Graphics::Panel::Layout;

		// Side-by-side identity controls keep both DropBoxes' expanded footprints reserved.
		const auto identity_row = Layout::row({Layout::content(name_input_component_),
											   Layout::content(gender_box_component_),
											   Layout::content(species_box_component_)},
											  {.spacing = 10, .cross_align = Layout::CrossAlign::START});

		const auto position_row =
			Layout::row({Layout::content(x_input_component_), Layout::content(y_input_component_)},
						{.spacing = 10, .cross_align = Layout::CrossAlign::START});

		panel.set_layout(Layout::column(
			{Layout::content(identity_row),
			 Layout::content(position_row),
			 Layout::content(make_creature_button_component_)},
			{.padding = {.left = 20, .top = 20}, .spacing = 10, .cross_align = Layout::CrossAlign::START}));
		return panel;
	}

} // namespace KApp::Tabs::Creating
