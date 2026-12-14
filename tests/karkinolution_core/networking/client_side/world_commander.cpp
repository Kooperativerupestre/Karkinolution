#include "karkinolution/networking/client_side/client/client.hpp"
#include "karkinolution/networking/client_side/interpreters/corpse.hpp"
#include "karkinolution/networking/client_side/interpreters/system.hpp"
#include "karkinolution/networking/client_side/world/commanders/world.hpp"
#include "karkinolution/networking/port.hpp"
#include "karkinolution/networking/server_side/server/server.hpp"
#include "karkinolution/organism/entities/corpse/physiology.hpp"
#include "karkinolution/organism/entities/creature/constructor.hpp"
#include "karkinolution/testing/helpers/world.hpp"
#include "karkinolution/world/world_storage.hpp"

#include <asio/post.hpp>
#include <gtest/gtest.h>
#include <karkinolution/networking/asio_types.hpp>
#include <karkinolution/testing/fixtures/networking.hpp>
#include <thread>

using Karkinolution::Networking::IoContext;
using Karkinolution::Networking::PORT;
using Karkinolution::Networking::ClientSide::Client::Client;
using Karkinolution::Networking::ClientSide::Client::Config;
using Karkinolution::Networking::ClientSide::Interpreters::Corpse::see_corpse;
using Karkinolution::Networking::ClientSide::Interpreters::System::config;
using Karkinolution::Networking::ClientSide::World::Commanders::World::tick_world;
using Karkinolution::Testing::Networking::ClientTest;
using LocalWorld = Karkinolution::Networking::ClientSide::World::World;
using Karkinolution::World::World;
using Karkinolution::World::WorldStorage;
using ServerType = Karkinolution::Networking::ServerSide::Server::Server;

TEST_F(ClientTest, WorldTickSynchronizesChangedCorpseInLocalWorld) {
	IoContext server_io;

	World      server_world = Karkinolution::Testing::World::make_small_world();
	const auto creature =
		Karkinolution::Organisms::Entities::Creature::Constructor::CreatureConstructor::from_blueprint();
	auto       corpse    = Karkinolution::Organisms::Entities::Corpse::Physiology::generate_corpse(creature);
	const auto corpse_id = corpse.id;
	ASSERT_TRUE(server_world.add(std::move(corpse)));
	const auto world_id = server_world.get_id();

	WorldStorage storage;
	ASSERT_TRUE(storage.add(std::move(server_world)));
	ServerType  application_server{server_io, PORT, storage};
	std::thread server_thread{[&] {
		server_io.run();
	}};

	LocalWorld local_world{world_id};
	{
		Client client{io, Config{.host = "127.0.0.1", .port = PORT}};
		try {
			client.connect();
			ASSERT_TRUE(config(client, world_id).value_or(false));

			const auto initial_corpse = see_corpse(client, corpse_id);
			ASSERT_TRUE(initial_corpse);
			const auto initial_raw_meat = initial_corpse->raw_meat.value;
			ASSERT_TRUE(local_world.add(*initial_corpse));

			tick_world(client, local_world);

			ASSERT_EQ(local_world.get_corpses().size(), 1);
			EXPECT_FLOAT_EQ(local_world.get_corpses().front().raw_meat.value, initial_raw_meat * 0.1f);
		} catch (const std::exception &error) {
			ADD_FAILURE() << "World tick failed: " << error.what();
		}
		client.stop_new_async_operations();
		client.wait_until_zero_async_operations();
	}

	asio::post(server_io, [&] {
		application_server.stop();
	});
	server_thread.join();
}
