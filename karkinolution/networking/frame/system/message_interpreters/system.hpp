#pragma once

#include "karkinolution/networking/connection_id.hpp"
#include "karkinolution/networking/frame/system/interpreter.hpp"
#include "karkinolution/networking/frame/system/message_interpreters/models.hpp"
#include "shared/binary/fields.hpp"
#include "shared/core/id.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace Karkinolution::Networking::Frames::System::MessageInterpreters {
	namespace Request {
		namespace SRI {
			namespace Layout {
				namespace Handshake {
					using ClientId = KShared::Binary::Field<0, sizeof(KShared::Core::Id::BaseIdType)>;
					inline constexpr std::size_t TOTAL_SIZE = ClientId::END;
				} // namespace Handshake

				namespace Config {
					using HasWorldId = KShared::Binary::Field<0, sizeof(bool)>;
					using WorldId    = KShared::Binary::Next<HasWorldId, sizeof(Karkinolution::World::WorldId)>;
					inline constexpr std::size_t TOTAL_SIZE = WorldId::END;
				} // namespace Config

				namespace CreateWorld {
					using Payload = Interpreter::WorldPreset::SRI::Bytes;
				} // namespace CreateWorld
			} // namespace Layout

			std::array<std::byte, Layout::Handshake::TOTAL_SIZE>
			make_handshake(KShared::Core::Id::BaseIdType client_id);
			std::array<std::byte, Layout::Config::TOTAL_SIZE>
												 make_config(std::optional<Karkinolution::World::WorldId> world_id);
			Interpreter::WorldPreset::SRI::Bytes make_create_world(const Karkinolution::World::WorldPreset &preset);
		} // namespace SRI

		namespace DSI {
			KShared::Core::Id::BaseIdType get_handshake(const std::vector<std::byte> &bytes, std::size_t offset = 0);
			std::optional<Karkinolution::World::WorldId> get_config(const std::vector<std::byte> &bytes,
																	std::size_t                   offset = 0);
			Karkinolution::World::WorldPreset            get_create_world(const std::vector<std::byte> &bytes,
																		  std::size_t                   offset = 0);
		} // namespace DSI
	} // namespace Request

	namespace Layout::WorldCreated {
		using HasWorldId = KShared::Binary::Field<0, sizeof(bool)>;
		using WorldId    = KShared::Binary::Next<HasWorldId, sizeof(Karkinolution::World::WorldId)>;

		inline constexpr std::size_t TOTAL_SIZE = WorldId::END;
	} // namespace Layout::WorldCreated

	namespace DSI {
		Models::WorldCreatedOutput get_world_created(const std::vector<std::byte> &bytes, std::size_t offset = 0);
	} // namespace DSI

	namespace Layout::ResponseHandshake {
		using ConnectionIdField                 = KShared::Binary::Field<0, sizeof(ConnectionId)>;
		inline constexpr std::size_t TOTAL_SIZE = ConnectionIdField::END;
	} // namespace Layout::ResponseHandshake

	namespace Response::SRI {
		std::array<std::byte, Layout::ResponseHandshake::TOTAL_SIZE> make_handshake(ConnectionId connection_id);
		std::array<std::byte,
				   ::Karkinolution::Networking::Frames::System::Interpreter::SRI::Layout::ConfigOutput::TotalSize>
		make_config_output(const ConfigOutput &output);
		std::array<std::byte, Layout::WorldCreated::TOTAL_SIZE>
		make_world_created(const Models::WorldCreatedOutput &output);
	} // namespace Response::SRI

	namespace Response::DSI {
		ConnectionId get_handshake(const std::vector<std::byte> &bytes, std::size_t offset = 0);
	} // namespace Response::DSI
} // namespace Karkinolution::Networking::Frames::System::MessageInterpreters
