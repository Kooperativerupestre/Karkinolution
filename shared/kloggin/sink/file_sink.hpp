#pragma once

#include <filesystem>
#include <fstream>
#include <shared/kloggin/sink/sink_interface.hpp>
#include <stdexcept>
#include <string>

namespace KShared {
	namespace KLoggin {
		namespace Sink {
			template <std::size_t MaxEntries> class FileSink {
				private:

					std::ofstream         file;
					std::filesystem::path path_;

					std::size_t entries = 0;

				public:

					explicit FileSink(const std::filesystem::path &path)
						: file(path, std::ios::out | std::ios::app)
						, path_(path) {

						if (!file.is_open()) {
							throw std::runtime_error("Failed to open log file: " + path.string());
						}
					}

					void write(const std::string &message) {
						if (entries > MaxEntries) {
							return;
						}
						entries++;
						file << message << "\n";
						file.flush();
						if (!file.good()) {
							throw std::runtime_error("Failed to write log on file: " + path_.string());
						}
					}
			};
		} // namespace Sink
	} // namespace KLoggin
} // namespace KShared
