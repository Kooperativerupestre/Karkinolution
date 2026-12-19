#include "karkinolution/networking/server_side/server/server.hpp"

#include "karkinolution/logger.hpp"
#include "karkinolution/world/world.hpp"
#include "karkinolution/world/world_storage.hpp"

#include <asio/io_context.hpp>
#include <karkinolution/networking/port.hpp>
#include <karkinolution/networking/server_side/run_server.hpp>
static_assert(sizeof(float) == 4);
static_assert(sizeof(double) == 8);
static_assert(sizeof(int) == 4);
static_assert(sizeof(long long) == 8);

int main() {
	Karkinolution::Networking::ServerSide::run_server(std::stop_token{});
	Karkinolution::logger.shutdown();
	return 0;
}