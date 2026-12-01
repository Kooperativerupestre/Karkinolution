#include <filesystem>
#include <gtest/gtest.h>
#include <iostream>
#include <iterator>
#include <memory>
#include <shared/kloggin/log_dispatcher.hpp>
#include <sstream>

using KShared::KLoggin::LogDispatcher;
using KShared::KLoggin::Sink::ConsoleSink;
using KShared::KLoggin::Sink::ConsoleSinkOutput;
using KShared::KLoggin::Sink::FileSink;
using KShared::KLoggin::Sink::Mb;

TEST(KLogginLogDispatcher, ReportsConfiguredSlotsAndRejectsDuplicateEmplace) {
	using Console    = ConsoleSink<ConsoleSinkOutput::STDOUT>;
	using File       = FileSink<Mb{1024}, 1>;
	using Dispatcher = LogDispatcher<Console, File>;

	const auto path = std::filesystem::temp_directory_path() / "kloggin_dispatcher.log";
	std::filesystem::remove(path);

	Dispatcher dispatcher;
	EXPECT_FALSE(dispatcher.console_write("ignored"));
	EXPECT_FALSE(dispatcher.file_write("ignored"));

	Console console;
	EXPECT_TRUE(dispatcher.emplace(std::move(console)));

	Console duplicate_console;
	EXPECT_FALSE(dispatcher.emplace(std::move(duplicate_console)));

	std::ostringstream console_output;
	auto*              original_buffer = std::cout.rdbuf(console_output.rdbuf());
	EXPECT_TRUE(dispatcher.console_write("console message"));
	std::cout.rdbuf(original_buffer);
	EXPECT_EQ(console_output.str(), "console message\n");

	File file(path);
	EXPECT_TRUE(dispatcher.emplace(std::move(file)));
	EXPECT_TRUE(dispatcher.file_write("file message"));

	std::ifstream     input(path);
	const std::string contents{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
	EXPECT_EQ(contents, "file message\n");

	std::filesystem::remove(path);
}
