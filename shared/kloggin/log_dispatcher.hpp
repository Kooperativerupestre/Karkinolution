#pragma once

#include "shared/kloggin/sink/console_sink.hpp"
#include "shared/kloggin/sink/file_sink.hpp"

#include <optional>
#include <string>
#include <utility>

namespace KShared::KLoggin {
	class LogDispatcher {
		private:

			std::optional<Sink::ConsoleSink> console_sink_;
			std::optional<Sink::FileSink>    file_sink_;

		public:

			bool emplace(Sink::ConsoleSink &&sink) {
				if (console_sink_) {
					return false;
				}

				console_sink_.emplace(std::move(sink));
				return true;
			}

			bool emplace(Sink::FileSink &&sink) {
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
