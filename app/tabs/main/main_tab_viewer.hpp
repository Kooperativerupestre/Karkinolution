#pragma once

#include "app/aliases.hpp"
#include "app/world_environment.hpp"
#include "opsiamethystos/drivers/font.hpp"
#include "opsiamethystos/drivers/font_manager.hpp"
#include "opsiamethystos/graphics/panel/components/board.hpp"
#include "opsiamethystos/graphics/panel/components/medium_level/console.hpp"

#include <chrono>
#include <cstddef>

namespace KApp::Tabs::Main {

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

} // namespace KApp::Tabs::Main
