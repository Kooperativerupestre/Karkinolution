#pragma once

#include "karkinolution/networking/frame/base/contract.hpp"
#include "karkinolution/networking/frame/base/layout.hpp"
#include "karkinolution/networking/frame/system/contract.hpp"
#include "karkinolution/world/world.hpp"
#include "shared/binary/fields.hpp"

namespace Karkinolution {
	namespace Networking {
		namespace Frames::System {
			namespace Layout {
				using DeclaredSize = Base::Layout::DeclaredSize;
				using Type         = Base::Layout::Type;
				using SubType      = Base::Layout::SubType;

				namespace Request {
					using Id             = KShared::Binary::Next<SubType, sizeof(Base::RequestId)>;
					using GenericPayload = KShared::Binary::Field<Id::END, 0>;
					inline constexpr std::size_t FIXED_HEADER_SIZE = GenericPayload::END;

					namespace ST {
						namespace Config {
							using Payload = KShared::Binary::Field<Id::END, 0>;

							inline constexpr std::size_t FIXED_HEADER_SIZE = Payload::END;
						} // namespace Config

						namespace GetAllWorldIds {
							using Payload = KShared::Binary::Field<Id::END, 0>;

							inline constexpr std::size_t FIXED_HEADER_SIZE = Payload::END;
						} // namespace GetAllWorldIds

						namespace CreateWorld {
							using AutoConnect = KShared::Binary::Field<Id::END, sizeof(bool)>;
							using Payload     = KShared::Binary::Field<AutoConnect::END, 0>;

							inline constexpr std::size_t FIXED_HEADER_SIZE = Payload::END;
						} // namespace CreateWorld
					} // namespace ST
				} // namespace Request

				namespace Response {
					using RequestId      = KShared::Binary::Next<SubType, sizeof(Base::RequestId)>;
					using GenericPayload = KShared::Binary::Field<RequestId::END, 0>;
					inline constexpr std::size_t FIXED_HEADER_SIZE = GenericPayload::END;

					namespace ST {
						namespace WorldState {
							using Payload = KShared::Binary::Field<RequestId::END, 0>;

							inline constexpr std::size_t FIXED_HEADER_SIZE = Payload::END;
						} // namespace WorldState

						namespace AllWorldIds {
							using Payload = KShared::Binary::Field<RequestId::END, 0>;

							inline constexpr std::size_t FIXED_HEADER_SIZE = Payload::END;
						} // namespace AllWorldIds

						namespace WorldCreated {
							using Payload = KShared::Binary::Field<RequestId::END, 0>;

							inline constexpr std::size_t FIXED_HEADER_SIZE = Payload::END;
						} // namespace WorldCreated
					} // namespace ST
				} // namespace Response
			} // namespace Layout
		} // namespace Frames::System
	} // namespace Networking
} // namespace Karkinolution
