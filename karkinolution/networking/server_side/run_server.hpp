#pragma once

#include <functional>
#include <stop_token>

namespace Karkinolution {
	namespace Networking {
		namespace ServerSide {
			void run_server(std::stop_token stop_token, std::function<void()> on_ready = {});
		} // namespace ServerSide
	} // namespace Networking
} // namespace Karkinolution