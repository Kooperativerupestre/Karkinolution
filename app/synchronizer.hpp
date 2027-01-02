#pragma once

#include "app/aliases.hpp"
#include "app/graphics/drawer.hpp"
#include "app/world_environment.hpp"
#include "opsiamethystos/drivers/font.hpp"
#include "opsiamethystos/drivers/font_manager.hpp"
#include "opsiamethystos/graphics/panel/components/board.hpp"
#include "opsiamethystos/graphics/panel/components/component.hpp"
#include "opsiamethystos/graphics/panel/components/medium_level/console.hpp"
#include "opsiamethystos/graphics/panel/tabs_manager.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"

#include <chrono>
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace KApp {

	void add_to_panel(Panel                            &panel,
					  const std::shared_ptr<Component> &component,
					  const char*                       component_name,
					  const char*                       panel_name);

	class MainTabViewer {
		private:

			using Console = Opsiamethystos::Graphics::Panel::Components::MediumLevel::Console;

			static constexpr std::size_t               EVENT_BATCH_LIMIT  = 200;
			static constexpr std::chrono::milliseconds EVENT_WAIT_TIMEOUT = std::chrono::milliseconds{75};
			static constexpr std::chrono::milliseconds TICK_INTERVAL      = std::chrono::milliseconds{700};
			static constexpr float                     CONSOLE_WIDTH      = 400.0F;
			static constexpr float                     CONSOLE_BORDER     = 2.0F;
			static constexpr float                     CONSOLE_TITLE_H    = 36.0F;
			static constexpr float                     CONSOLE_BODY_H     = 440.0F;
			static constexpr float                     STATS_WIDTH        = 140.0F;
			static constexpr float                     STATS_LINE_HEIGHT  = 30.0F;
			static constexpr float                     ACTION_HEIGHT      = 100.0F;
			static constexpr float                     MAP_AREA_RATIO     = 0.7F;
			static constexpr float                     PANEL_HEIGHT       = 800.0F;
			static constexpr float                     STATUS_HEIGHT      = 40.0F;
			static constexpr float                     HEADER_SPACING     = 10.0F;
			static constexpr float                     MAP_STACK_SPACING  = 8.0F;

			WorldEnvironment &environment;

			const Opsiamethystos::Drivers::Font::FontsManager &fonts_manager_;
			Opsiamethystos::Drivers::Font::FontId              font_id_;

			ComponentsStorage components;

			Panel                                &panel;
			std::size_t                           ticks_count_{};
			std::size_t                           deaths_count_{};
			bool                                  paused_{};
			std::chrono::steady_clock::time_point next_tick_at_;

			void     toggle_ticks();
			void     tick_if_due();
			void     tick_and_collect_events();
			void     update_statistics(const World &world);
			void     reserve_components();
			Console &get_console();
			void     update_components();

			template <typename T> T &get_component(std::size_t index);

		public:

			MainTabViewer(WorldEnvironment                                  &environment,
						  Panel                                             &panel,
						  const Opsiamethystos::Drivers::Font::FontsManager &fonts_manager,
						  Opsiamethystos::Drivers::Font::FontId              font_id);

			void run();
			void run_scheduled_tick();

			Opsiamethystos::Graphics::Panel::Components::Board &get_board();
	};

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

	class CreaturesTabViewer {
		private:

			std::shared_ptr<Component>  sprite_board_component_;
			std::shared_ptr<Component>  table_component_;
			std::shared_ptr<Component>  details_table_component_;
			std::shared_ptr<Component>  id_input_component_;
			Graphics::CreatureSpriteMap creature_sprites_;
			std::vector<Creature>       current_world_creatures_;

			void                              update_details(const std::string &entered_id);
			static std::shared_ptr<Component> make_table(float                              width,
														 float                              height,
														 std::vector<std::string>           headers,
														 std::vector<Math::Geometry::Width> column_widths);

		public:

			CreaturesTabViewer();

			[[nodiscard]] Panel create_panel() const;
			void                run(const std::vector<Creature> &creatures);
	};

	class Synchronizer {
		private:

			static constexpr std::size_t                 MAIN_TAB_INDEX      = 0;
			static constexpr std::size_t                 CREATURES_TAB_INDEX = 1;
			static constexpr std::size_t                 CREATING_TAB_INDEX  = 2;
			Opsiamethystos::Graphics::Panel::TabsManager tabs_manager;
			WorldEnvironment                             environment;
			MainTabViewer                                main_tab_viewer;
			CreaturesTabViewer                           creatures_tab_viewer;
			CreatingTabViewer                            creating_tab_viewer;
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
