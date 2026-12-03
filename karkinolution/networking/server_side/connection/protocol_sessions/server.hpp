#pragma once

#include "karkinolution/logger.hpp"
#include "karkinolution/networking/frame/analyzer.hpp"
#include "karkinolution/networking/frame/frame_accumulator.hpp"
#include "karkinolution/networking/frame/system/contract.hpp"
#include "karkinolution/networking/frame/system/core_aliases.hpp"
#include "karkinolution/networking/frame/system/models.hpp"
#include "karkinolution/networking/frame/system/parser/parser.hpp"
#include "karkinolution/networking/response_queue.hpp"
#include "karkinolution/networking/scope/layout.hpp"
#include "karkinolution/networking/server_side/connection/protocol_sessions/response_queue.hpp"
#include "karkinolution/networking/server_side/connection/simulation_adapter/simulation_adapter.hpp"
#include "karkinolution/networking/server_side/system_output_queue.hpp"
#include "karkinolution/world/world.hpp"
#include "shared/binary/byte_range.hpp"
#include "shared/core/error.hpp"
#include "shared/functional/unique_gift.hpp"

#include <format>
#include <iostream>
#include <karkinolution/networking/frame/system/processor.hpp>
#include <optional>

namespace Karkinolution::Networking::ServerSide::Connection::ProtocolSessions {

} // namespace Karkinolution::Networking::ServerSide::Connection::ProtocolSessions