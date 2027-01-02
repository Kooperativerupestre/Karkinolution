#pragma once

#include "app/aliases.hpp"
#include "app/graphics/drawer.hpp"
#include "app/tabs/creating/creating_tab_viewer.hpp"
#include "app/tabs/creatures/creatures_tab_viewer.hpp"
#include "app/tabs/main/main_tab_viewer.hpp"
#include "app/world_environment.hpp"
#include "opsiamethystos/drivers/font.hpp"
#include "opsiamethystos/drivers/font_manager.hpp"
#include "opsiamethystos/graphics/panel/components/component.hpp"
#include "opsiamethystos/graphics/panel/tabs_manager.hpp"

#include <cstddef>
#include <memory>

namespace KApp {

	void add_to_panel(Panel                            &panel,
					  const std::shared_ptr<Component> &component,
					  const char*                       component_name,
					  const char*                       panel_name);

	class Synchronizer {
		private:

			static constexpr std::size_t                 MAIN_TAB_INDEX      = 0;
			static constexpr std::size_t                 CREATURES_TAB_INDEX = 1;
			static constexpr std::size_t                 CREATING_TAB_INDEX  = 2;
			Opsiamethystos::Graphics::Panel::TabsManager tabs_manager;
			WorldEnvironment                             environment;
			Tabs::Main::MainTabViewer                    main_tab_viewer;
			Tabs::Creatures::CreaturesTabViewer          creatures_tab_viewer;
			Tabs::Creating::CreatingTabViewer            creating_tab_viewer;
			Graphics::Drawer                             drawer;

		public:

			Synchronizer(const Opsiamethystos::Drivers::Font::FontsManager &fonts_manager,
						 Opsiamethystos::Drivers::Font::FontId              font_id);

			bool has_current_world() const;
			bool is_connected() const;
			void connect();
			void disconnect();
			void run();
	};
} // namespace KApp
