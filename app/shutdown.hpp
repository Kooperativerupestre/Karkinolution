#pragma once

#include "app/logger.hpp"

namespace KApp {
	void shutdown() {
		app_logger.shutdown();
	}
} // namespace KApp