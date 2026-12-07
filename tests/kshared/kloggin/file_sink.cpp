#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>
#include <iterator>
#include <shared/kloggin/sink/file_sink.hpp>
#include <string>

using KShared::KLoggin::Sink::FileSink;
using KShared::KLoggin::Sink::Mib;

TEST(KLogginFileSink, ClearsExistingFileOnlyWhenConfigured) {
	const auto path = std::filesystem::temp_directory_path() / "kloggin_file_sink_clear_existing.log";
	std::filesystem::remove(path);

	{
		std::ofstream existing_file(path);
		existing_file << "existing\n";
	}

	{
		FileSink file_sink(path, false, Mib{1024}, 1);
		file_sink.write("appended");
	}

	{
		std::ifstream     file(path);
		const std::string contents{std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
		EXPECT_EQ(contents, "existing\nappended\n");
	}

	{
		FileSink file_sink(path, true, Mib{1024}, 1);
		file_sink.write("fresh");
	}

	{
		std::ifstream     file(path);
		const std::string contents{std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
		EXPECT_EQ(contents, "fresh\n");
	}

	std::filesystem::remove(path);
}
