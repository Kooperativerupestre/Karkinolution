#include <asio/io_context.hpp>
#include <asio/post.hpp>
#include <karkinolution/networking/server_side/run_server.hpp>
#include <karkinolution/networking/server_side/server/server.hpp>
#include <karkinolution/world/preset.hpp>
#include <karkinolution/world/world.hpp>
#include <karkinolution/world/world_storage.hpp>
#include <utility>

namespace Karkinolution {
	namespace Networking {
		void ServerSide::run_server(std::stop_token stop_token, std::function<void()> on_ready) {
			asio::io_context io_context;


			Karkinolution::World::WorldPreset preset{
				.seed    = 1,
				.size    = KShared::Math::Units::Size{.width  = KShared::Math::Units::Width{100.0},
													  .height = KShared::Math::Units::Height{100.0}},
				.epsilon = 5.0f};

			Karkinolution::World::World        world{preset};
			Karkinolution::World::WorldStorage storage;
			storage.add(std::move(world));
			Karkinolution::Networking::ServerSide::Server::Server server(io_context,
																		 Karkinolution::Networking::PORT,
																		 storage);


			std::stop_callback on_stop(stop_token, [&io_context] {
				io_context.stop();
			});
			if (on_ready) {
				asio::post(io_context, std::move(on_ready));
			}

			io_context.run();
		}
	} // namespace Networking
} // namespace Karkinolution