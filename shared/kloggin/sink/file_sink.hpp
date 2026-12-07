#pragma once


#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <shared/filesystem/methods.hpp>
#include <shared/kloggin/sink/sink_interface.hpp>
#include <stdexcept>
#include <string_view>

namespace KShared {
	namespace KLoggin {
		namespace Sink {

			struct Mib {
					int value;

					[[nodiscard]] std::size_t constexpr to_bytes() const {
						return value * 1024 * 1024;
					}
			};

			class FileSink {
				private:

					std::ofstream         file;
					std::size_t           max_bytes_per_file_;
					std::filesystem::path path_;
					std::size_t           max_backup_files_;
					bool                  clear_existing_file_on_start_;

					std::size_t current_file_size = 0;

					void close_file();

					void open_file();

					void rotate();

					bool need_rotation() const;

					bool need_rotation(std::size_t entry_size) const;


				public:

					explicit FileSink(const std::filesystem::path &path,
									  bool                         clear_existing_file_on_start,
									  Mib                          max_mb_per_file,
									  std::size_t                  max_backup_files)

						: max_bytes_per_file_(max_mb_per_file.to_bytes())
						, max_backup_files_(max_backup_files)
						, clear_existing_file_on_start_(clear_existing_file_on_start)
						, file(path, std::ios::out | (clear_existing_file_on_start ? std::ios::trunc : std::ios::app))
						, path_(path) {

						if (!clear_existing_file_on_start) {
							if (FileSystem::exists(path.string())) {
								current_file_size = std::filesystem::file_size(path);
							}
						}

						if (!file.is_open()) {
							throw std::runtime_error("Failed to open log file: " + path.string());
						}
					}

					void write(const std::string_view message);
			};

			static_assert(Sink<FileSink>);
		} // namespace Sink
	} // namespace KLoggin
} // namespace KShared
