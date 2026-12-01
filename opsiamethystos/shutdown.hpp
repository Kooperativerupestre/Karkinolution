#pragma once

#include "opsiamethystos/logger.hpp"

namespace Opsiamethystos {
	void shutdown() {
		opsiamethystos_logger.shutdown();
	}
} // namespace Opsiamethystos