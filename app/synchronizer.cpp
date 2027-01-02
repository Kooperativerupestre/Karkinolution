#include "app/synchronizer.hpp"

#include "app/commanders/world.hpp"
#include "app/pre_processing/event_formatter.hpp"
#include "app/theme.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/button.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/rectangle.hpp"
#include "opsiamethystos/graphics/panel/layout/layout.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <format>
#include <optional>
#include <stdexcept>
#include <utility>

namespace KApp {

	void add_to_panel(Panel                            &panel,
					  const std::shared_ptr<Component> &component,
					  const char*                       component_name,
					  const char*                       panel_name) {
		if (!panel.add(component)) {
			throw std::runtime_error(std::format("Failed to add {} to {} panel", component_name, panel_name));
		}
	}

	template <typename T> T &MainTabViewer::get_component(std::size_t index) {
		return std::get<T>(components.share(index).value()->get_data());
	}

	void MainTabViewer::toggle_ticks() {
		paused_ = !paused_;
		get_component<Button>(2).set_text(paused_ ? ">" : "||");
		if (!paused_) {
			next_tick_at_ = std::chrono::steady_clock::now() + TICK_INTERVAL;
		}
	}

	void MainTabViewer::tick_if_due() {
		if (paused_) {
			return;
		}

		const auto now = std::chrono::steady_clock::now();
		if (now < next_tick_at_) {
			return;
		}

		tick_and_collect_events();
		next_tick_at_ = std::chrono::steady_clock::now() + TICK_INTERVAL;
	}

	void MainTabViewer::tick_and_collect_events() {
		environment.throw_if_no_connected("To tick the world, the environment should be connected");

		auto current_world = environment.take_current_world();
		if (!current_world) {
			throw std::runtime_error("No current world is selected");
		}

		auto &world = current_world->get();
		Commanders::World::tick_world(environment, world);

		const auto events  = environment.pop_n_for(EVENT_BATCH_LIMIT, EVENT_WAIT_TIMEOUT);
		auto      &console = get_console();
		for (const auto &event : events) {
			if (event.kind_is(Karkinolution::World::Events::Kind::DEATH)) {
				++deaths_count_;
			}
			console.append_line(PreProcessing::format_event(event, world));
		}
		++ticks_count_;
		update_statistics(current_world->get());
	}

	void MainTabViewer::update_statistics(const World &world) {
		get_component<Label>(9).set_text(std::format("World ticks: {}", ticks_count_));
		get_component<Label>(10).set_text(std::format("Creatures: {}", world.get_creatures().size()));
		get_component<Label>(11).set_text(std::format("Bodies: {}", world.get_corpses().size()));
		get_component<Label>(12).set_text(std::format("Deaths: {}", deaths_count_));
	}

	void MainTabViewer::reserve_components() {
		using Rectangle = Opsiamethystos::Graphics::Panel::Components::LowLevel::Rectangle;

		// Connection status label -> Label
		components.emplace(
			0,
			Component{Label{Math::Geometry::Rectangle{Math::Geometry::Position{0.0f, 0.0f}, 160.0F, STATUS_HEIGHT},
							"Disconnected",
							Theme::surface,
							Theme::status_disconnected,
							24}});

		components.emplace(1,
						   Component{Opsiamethystos::Graphics::Panel::Components::Board{
							   Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, 480, 480}}});

		// The pause/play glyph reflects whether automatic world ticks are enabled.
		components.emplace(2,
						   Component{Button{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, 160, 100},
											[this]() {
												toggle_ticks();
											},
											Theme::button_styles(),
											"||",
											Theme::text_primary,
											24}});

		components.emplace(
			9,
			Component{
				Label{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, STATS_WIDTH, STATS_LINE_HEIGHT},
					  "World ticks: 0",
					  Theme::surface,
					  Theme::text_primary,
					  24}});
		components.emplace(
			10,
			Component{
				Label{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, STATS_WIDTH, STATS_LINE_HEIGHT},
					  "Creatures: 0",
					  Theme::surface,
					  Theme::text_primary,
					  24}});
		components.emplace(
			11,
			Component{
				Label{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, STATS_WIDTH, STATS_LINE_HEIGHT},
					  "Bodies: 0",
					  Theme::surface,
					  Theme::text_primary,
					  24}});
		components.emplace(
			12,
			Component{
				Label{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, STATS_WIDTH, STATS_LINE_HEIGHT},
					  "Deaths: 0",
					  Theme::surface,
					  Theme::text_primary,
					  24}});

		// Events console
		components.emplace(3,
						   Component{Console{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F},
																	   CONSOLE_WIDTH - 2.0F * CONSOLE_BORDER,
																	   CONSOLE_BODY_H},
											 fonts_manager_,
											 Console::Style{.font           = font_id_,
															.font_size      = 24,
															.letter_spacing = std::nullopt,
															.line_spacing   = 4.0F,
															.color          = Theme::text_primary}}});

		// Events console title & border frame
		components.emplace(
			4,
			Component{
				Label{Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, CONSOLE_WIDTH, CONSOLE_TITLE_H},
					  "Events",
					  Theme::table_header,
					  Theme::text_primary,
					  24}});

		components.emplace(
			5,
			Component{Rectangle{
				Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, CONSOLE_WIDTH, CONSOLE_BORDER},
				Theme::border}});
		components.emplace(
			6,
			Component{Rectangle{
				Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, CONSOLE_WIDTH, CONSOLE_BORDER},
				Theme::border}});
		components.emplace(
			7,
			Component{Rectangle{
				Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, CONSOLE_BORDER, CONSOLE_BODY_H},
				Theme::border}});
		components.emplace(
			8,
			Component{Rectangle{
				Math::Geometry::Rectangle{Math::Geometry::Position{0.0F, 0.0F}, CONSOLE_BORDER, CONSOLE_BODY_H},
				Theme::border}});
	}

	MainTabViewer::Console &MainTabViewer::get_console() {
		return get_component<Console>(3);
	}

	void MainTabViewer::update_components() {
		// slot 0 -> connection status
		auto &status = get_component<Label>(0);
		if (environment.is_connected()) {
			status.set_text("Connected");
			status.set_text_color(Theme::status_connected);
		} else {
			status.set_text("Disconnected");
			status.set_text_color(Theme::status_disconnected);
		}
	}

	MainTabViewer::MainTabViewer(WorldEnvironment                                  &environment,
								 Panel                                             &panel,
								 const Opsiamethystos::Drivers::Font::FontsManager &fonts_manager,
								 Opsiamethystos::Drivers::Font::FontId              font_id)
		: environment(environment)
		, fonts_manager_(fonts_manager)
		, font_id_(font_id)
		, components(13)
		, panel(panel)
		, next_tick_at_(std::chrono::steady_clock::now() + TICK_INTERVAL) {
		reserve_components();

		for (std::size_t i = 0; i < 13; ++i) {
			panel.add(components.share(i).value());
		}

		update_components();

		namespace Layout = Opsiamethystos::Graphics::Panel::Layout;
		namespace Font   = Opsiamethystos::Drivers::Font;

		// The status text switches between "Connected" and "Disconnected". Reserving the width of
		// the widest one keeps the slot stable.
		const auto status_width = Font::measure_text("Disconnected", 24).width;

		const auto status_label =
			Layout::content(components.share(0).value(), {.width = status_width, .height = STATUS_HEIGHT});

		// Right-aligning the status label with right padding keeps it in the top-right corner
		// without pressing against the window edge.
		const auto controls =
			Layout::column({status_label}, {.padding = {.right = 30}, .cross_align = Layout::CrossAlign::END});

		// Frame the events console with a "Events" header and a 2px border box (400x480 total).
		const auto console_middle = Layout::row(
			{Layout::content(components.share(7).value(), {.width = CONSOLE_BORDER, .height = CONSOLE_BODY_H}),
			 Layout::content(components.share(3).value(),
							 {.width = CONSOLE_WIDTH - 2.0F * CONSOLE_BORDER, .height = CONSOLE_BODY_H}),
			 Layout::content(components.share(8).value(), {.width = CONSOLE_BORDER, .height = CONSOLE_BODY_H})},
			{.cross_align = Layout::CrossAlign::CENTER});

		const auto events_panel = Layout::column(
			{Layout::content(components.share(4).value(), {.width = CONSOLE_WIDTH, .height = CONSOLE_TITLE_H}),
			 Layout::content(components.share(5).value(), {.width = CONSOLE_WIDTH, .height = CONSOLE_BORDER}),
			 Layout::content(console_middle),
			 Layout::content(components.share(6).value(), {.width = CONSOLE_WIDTH, .height = CONSOLE_BORDER})},
			{.cross_align = Layout::CrossAlign::END});

		const float target_map_extent    = std::sqrt(1400.0F * 800.0F * MAP_AREA_RATIO);
		const float available_map_extent = PANEL_HEIGHT - STATUS_HEIGHT - HEADER_SPACING - STATS_LINE_HEIGHT
			- ACTION_HEIGHT - 2.0F * MAP_STACK_SPACING;
		const float map_extent     = std::min(target_map_extent, available_map_extent);
		const auto  statistics_row = Layout::row(
            {Layout::content(components.share(9).value(), {.width = STATS_WIDTH, .height = STATS_LINE_HEIGHT}),
			  Layout::content(components.share(10).value(), {.width = STATS_WIDTH, .height = STATS_LINE_HEIGHT}),
			  Layout::content(components.share(11).value(), {.width = STATS_WIDTH, .height = STATS_LINE_HEIGHT}),
			  Layout::content(components.share(12).value(), {.width = STATS_WIDTH, .height = STATS_LINE_HEIGHT})},
            {.spacing = 10.0F, .cross_align = Layout::CrossAlign::CENTER});
		const auto map_column = Layout::column(
			{Layout::content(statistics_row),
			 Layout::content(Layout::leaf(components.share(1).value(), {.width = map_extent, .height = map_extent})),
			 Layout::content(Layout::column({Layout::content(components.share(2).value())},
											{.cross_align = Layout::CrossAlign::CENTER}),
							 {.width = map_extent, .height = ACTION_HEIGHT})},
			{.spacing = MAP_STACK_SPACING, .cross_align = Layout::CrossAlign::START});

		const auto main_area = Layout::row(
			{Layout::content(map_column), Layout::fill(events_panel)},
			{.padding = {.left = 40, .right = 30}, .spacing = 30, .cross_align = Layout::CrossAlign::CENTER});

		panel.set_layout(Layout::column({Layout::content(controls), Layout::content(main_area)},
										{.spacing = HEADER_SPACING, .cross_align = Layout::CrossAlign::STRETCH}));
	}

	void MainTabViewer::run() {
		update_components();
		if (const auto current_world = environment.take_current_world()) {
			update_statistics(current_world->get());
		}
	}

	void MainTabViewer::run_scheduled_tick() {
		tick_if_due();
	}

	Opsiamethystos::Graphics::Panel::Components::Board &MainTabViewer::get_board() {
		return get_component<Opsiamethystos::Graphics::Panel::Components::Board>(1);
	}

	Synchronizer::Synchronizer(const Opsiamethystos::Drivers::Font::FontsManager &fonts_manager,
							   Opsiamethystos::Drivers::Font::FontId              font_id)
		: tabs_manager(Panel{Math::Geometry::Rectangle{Math::Geometry::Position{700, 500},
													   Math::Geometry::Width{1400},
													   Math::Geometry::Height{800}}},
					   Math::Geometry::Rectangle{Math::Geometry::Position{700, 50},
												 Math::Geometry::Width{1400},
												 Math::Geometry::Height{80}},
					   "Main",
					   Theme::tab_styles(),
					   Theme::text_primary,
					   GreaterThanZeroValue<int>{24},
					   Math::Geometry::Thickness{2})
		, main_tab_viewer(environment, tabs_manager.get_current_panel(), fonts_manager, font_id)
		, creating_tab_viewer(environment)
		, drawer(480, 480, main_tab_viewer.get_board()) {
		tabs_manager.add(creatures_tab_viewer.create_panel(), "Creatures");
		tabs_manager.add(creating_tab_viewer.create_panel(), "Creating");
	}

	bool Synchronizer::has_current_world() const {
		return environment.has_current_world();
	}

	bool Synchronizer::is_connected() const {
		return environment.is_connected();
	}

	void Synchronizer::connect() {
		environment.connect();
	}

	void Synchronizer::disconnect() {
		environment.disconnect();
	}

	void Synchronizer::run() {
		main_tab_viewer.run_scheduled_tick();
		const auto active_tab_index = tabs_manager.get_current_panel_index();
		if (active_tab_index == MAIN_TAB_INDEX) {
			main_tab_viewer.run();
			if (const auto world = environment.take_current_world()) {
				drawer.draw(world->get());
			}
		} else if (active_tab_index == CREATURES_TAB_INDEX) {
			if (const auto world = environment.take_current_world()) {
				creatures_tab_viewer.run(world->get().get_creatures());
			} else {
				creatures_tab_viewer.run({});
			}
		}

		const auto layout = tabs_manager.update();
		if (!layout) {
			throw std::runtime_error(std::string{Opsiamethystos::Graphics::Panel::to_string(layout.error().code)});
		}
		assert(!layout->overflowed);

		tabs_manager.draw();
	}
} // namespace KApp
