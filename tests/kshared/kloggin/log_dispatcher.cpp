#include "shared/kloggin/sink/console_sink.hpp"
#include "shared/kloggin/sink/file_sink.hpp"

#include <chrono>
#include <filesystem>
#include <gtest/gtest.h>
#include <iostream>
#include <iterator>
#include <shared/kloggin/log_dispatcher.hpp>
#include <sstream>

using KShared::KLoggin::LogDispatcher;
using KShared::KLoggin::Sink::ConsoleSink;
using KShared::KLoggin::Sink::ConsoleSinkOutput;
using KShared::KLoggin::Sink::FileSink;
using KShared::KLoggin::Sink::Mib;

TEST(KLogginLogDispatcher, DispatchesWriteToAllConfiguredSinks) {
	const auto path = std::filesystem::temp_directory_path()
		/ ("kloggin_dispatcher_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())
		   + ".log");

	std::ostringstream console_output;
	{
		LogDispatcher dispatcher{
			ConsoleSink{ConsoleSinkOutput::STDOUT},
			FileSink{path, false, Mib{5}, 3},
		};

		auto* original_buffer = std::cout.rdbuf(console_output.rdbuf());
		dispatcher.write("dispatched message");
		std::cout.rdbuf(original_buffer);
	}

	EXPECT_EQ(console_output.str(), "dispatched message\n");

	std::ifstream     input(path);
	const std::string contents{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
	input.close();
	EXPECT_EQ(contents, "dispatched message\n");

	std::filesystem::remove(path);
}
