#include <algorithm>
#include <filesystem>
#include <gtest/gtest.h>
#include <opsiamethystos/drivers/font_manager.hpp>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
	namespace Font     = Opsiamethystos::Drivers::Font;
	namespace Geometry = Opsiamethystos::Math::Geometry;

	struct FakeBackend {
			std::vector<std::filesystem::path>     loaded_paths;
			std::vector<std::vector<int32_t>>      loaded_codepoints;
			std::vector<Font::FontBackend::Handle> unloaded_handles;
			bool                                   measured  = false;
			bool                                   drawn     = false;
			bool                                   fail_load = false;

			Font::FontBackend backend() {
				return Font::FontBackend{.load =
											 [this](const std::filesystem::path   &path,
													const std::span<const int32_t> codepoints,
													const int32_t) {
												 if (fail_load) {
													 return Font::FontBackend::Handle{0};
												 }
												 loaded_paths.push_back(path);
												 loaded_codepoints.emplace_back(codepoints.begin(), codepoints.end());
												 return static_cast<Font::FontBackend::Handle>(loaded_paths.size());
											 },
										 .unload =
											 [this](const Font::FontBackend::Handle handle) {
												 unloaded_handles.push_back(handle);
											 },
										 .measure =
											 [this](const Font::FontBackend::Handle,
													const std::string_view text,
													const int32_t,
													const float) {
												 measured = true;
												 return Font::TextMeasurement{static_cast<float>(text.size()), 20.0F};
											 },
										 .draw =
											 [this](const Font::FontBackend::Handle,
													const std::string_view,
													const Geometry::Position &,
													const int32_t,
													const float,
													const KShared::Colors::Color &) {
												 drawn = true;
											 }};
			}
	};
} // namespace

TEST(FontsManager, LoadsMeasuresDrawsAndExplicitlyUnloadsAFont) {
	FakeBackend                fake;
	Font::FontId               id = 0;
	const std::vector<int32_t> codepoints{65, 0x00C9, 0x4E2D};

	{
		Font::FontsManager manager{fake.backend()};
		id = manager.load("assets/fonts/example.ttf", codepoints);

		EXPECT_EQ(id, 1U);
		EXPECT_TRUE(manager.contains(id));
		EXPECT_EQ(manager.loaded_count(), 1U);
		EXPECT_FLOAT_EQ(manager.measure(id, "text", 20, 1.0F).width, 4.0F);
		manager.draw(id, "text", {0, 0}, 20, 1.0F, KShared::Colors::Presets::White);
		EXPECT_TRUE(fake.measured);
		EXPECT_TRUE(fake.drawn);

		manager.unload(id);
		EXPECT_FALSE(manager.contains(id));
		EXPECT_EQ(manager.loaded_count(), 0U);
	}

	ASSERT_EQ(fake.loaded_paths.size(), 1U);
	ASSERT_EQ(fake.loaded_codepoints.size(), 1U);
	EXPECT_EQ(fake.loaded_codepoints.front(), codepoints);
	ASSERT_EQ(fake.unloaded_handles.size(), 1U);
	EXPECT_EQ(fake.unloaded_handles.front(), 1U);
}

TEST(FontsManager, DestructorUnloadsEveryRemainingFont) {
	FakeBackend fake;
	{
		Font::FontsManager manager{fake.backend()};
		static_cast<void>(manager.load("first.ttf"));
		static_cast<void>(manager.load("second.ttf"));
	}

	ASSERT_EQ(fake.unloaded_handles.size(), 2U);
	EXPECT_TRUE(std::ranges::is_permutation(fake.unloaded_handles, std::vector<Font::FontBackend::Handle>{1U, 2U}));
}

TEST(FontsManager, RejectsInvalidOperations) {
	FakeBackend        fake;
	Font::FontsManager manager{fake.backend()};

	EXPECT_THROW(static_cast<void>(manager.load({})), std::invalid_argument);
	fake.fail_load = true;
	EXPECT_THROW(static_cast<void>(manager.load("missing.ttf")), std::runtime_error);
	EXPECT_THROW(static_cast<void>(manager.measure(999, "text", 20)), std::invalid_argument);
	fake.fail_load = false;
	EXPECT_THROW(static_cast<void>(manager.measure(manager.load("valid.ttf"), "text", 0)), std::invalid_argument);
	EXPECT_THROW(manager.unload(999), std::invalid_argument);
}

TEST(FontsManager, RejectsAnIncompleteBackend) {
	EXPECT_THROW(Font::FontsManager manager{Font::FontBackend{}}, std::invalid_argument);
}

TEST(FontsManager, DefaultFontScopeRoutesSharedTextApisThroughTheManager) {
	FakeBackend        fake;
	Font::FontsManager manager{fake.backend()};
	const auto         id = manager.load("managed.ttf");

	{
		Font::DefaultFont active_font{manager, id};
		EXPECT_FLOAT_EQ(Font::measure_text("text", 20).width, 4.0F);
		Font::draw_text("text", {0, 0}, 20, KShared::Colors::Presets::White);
	}

	EXPECT_TRUE(fake.measured);
	EXPECT_TRUE(fake.drawn);
}
