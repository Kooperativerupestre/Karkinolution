#pragma once

#include "shared/kloggin/sink/console_sink.hpp"
#include "shared/kloggin/sink/file_sink.hpp"

#include <optional>
#include <string>
#include <utility>

namespace KShared::KLoggin {
	template <typename ConsoleSinkType = Sink::ConsoleSink<Sink::ConsoleSinkOutput::STDOUT>,
			  typename FileSinkType    = Sink::FileSink<>>
	class LogDispatcher {
		private:

			std::optional<ConsoleSinkType> console_sink_;
			std::optional<FileSinkType>    file_sink_;

		public:

			bool emplace(ConsoleSinkType &&sink) {
				if (console_sink_) {
					return false;
				}

				console_sink_.emplace(std::move(sink));
				return true;
			}

			bool emplace(FileSinkType &&sink) {
				if (file_sink_) {
					return false;
				}

				file_sink_.emplace(std::move(sink));
				return true;
			}

			[[nodiscard]] bool console_write(const std::string &message) {
				if (!console_sink_) {
					return false;
				}

				console_sink_->write(message);
				return true;
			}

			[[nodiscard]] bool file_write(const std::string &message) {
				if (!file_sink_) {
					return false;
				}

				file_sink_->write(message);
				return true;
			}
	};
} // namespace KShared::KLoggin
