#include "shared/kloggin/sink/console_sink.hpp"
#include "shared/kloggin/sink/file_sink.hpp"

#include <chrono>
#include <filesystem>
#include <gtest/gtest.h>
#include <iostream>
#include <iterator>
#include <shared/kloggin/log_dispatcher.hpp>
#include <sstream>
#include <utility>

using KShared::KLoggin::LogDispatcher;
using KShared::KLoggin::Sink::ConsoleSink;
using KShared::KLoggin::Sink::ConsoleSinkOutput;
using KShared::KLoggin::Sink::FileSink;
using KShared::KLoggin::Sink::Mib;

TEST(KLogginLogDispatcher, ReportsConfiguredSlotsAndRejectsDuplicateEmplace) {
	using Console    = ConsoleSink;
	using File       = FileSink;
	using Dispatcher = LogDispatcher;

	const auto path = std::filesystem::temp_directory_path()
		/ ("kloggin_dispatcher_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())
		   + ".log");

	{
		Dispatcher dispatcher;
		EXPECT_FALSE(dispatcher.console_write("ignored"));
		EXPECT_FALSE(dispatcher.file_write("ignored"));

		Console console{ConsoleSinkOutput::STDOUT};
		EXPECT_TRUE(dispatcher.emplace(std::move(console)));

		Console duplicate_console{ConsoleSinkOutput::STDOUT};
		EXPECT_FALSE(dispatcher.emplace(std::move(duplicate_console)));

		std::ostringstream console_output;
		auto*              original_buffer = std::cout.rdbuf(console_output.rdbuf());
		EXPECT_TRUE(dispatcher.console_write("console message"));
		std::cout.rdbuf(original_buffer);
		EXPECT_EQ(console_output.str(), "console message\n");

		File file(path, false, Mib{5}, 3);
		EXPECT_TRUE(dispatcher.emplace(std::move(file)));
		EXPECT_TRUE(dispatcher.file_write("file message"));
	}

	std::ifstream     input(path);
	const std::string contents{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
	input.close();
	EXPECT_EQ(contents, "file message\n");

	std::filesystem::remove(path);
}
