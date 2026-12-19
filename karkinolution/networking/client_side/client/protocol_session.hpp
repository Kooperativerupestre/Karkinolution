#pragma once

#include "karkinolution/networking/client_side/client/pending_request.hpp"
#include "karkinolution/networking/client_side/client/request_queue.hpp"
#include "karkinolution/networking/client_side/error.hpp"
#include "karkinolution/networking/frame/base/contract.hpp"
#include "karkinolution/networking/frame/frame_accumulator.hpp"
#include "karkinolution/networking/frame/system/contract.hpp"
#include "karkinolution/networking/frame/system/models.hpp"
#include "karkinolution/networking/frame/system/parser/internal.hpp"
#include "karkinolution/networking/frame/world/core_aliases.hpp"
#include "karkinolution/networking/frame/world/interpreters/models/event.hpp"
#include "karkinolution/networking/frame/world/models.hpp"
#include "karkinolution/networking/frame/world/parser/internal.hpp"
#include "karkinolution/networking/frame/world/parser/parser.hpp"
#include "karkinolution/networking/scope/layout.hpp"
#include "karkinolution/networking/scope/parser.hpp"
#include "shared/binary/byte_range.hpp"
#include "shared/core/error.hpp"
#include "shared/functional/unreachable_or_throw.hpp"

#include <array>
#include <cassert>
#include <cstddef>
#include <deque>
#include <functional>
#include <iostream>
#include <karkinolution/networking/frame/system/parser/parser.hpp>
#include <karkinolution/networking/frame/world/interpreters/event.hpp>
#include <memory>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace Karkinolution::Networking::ClientSide::Protocol {
	using BufferExistence = Frames::FrameExistence;

	class WorldSession {
		public:

			using RequestId           = Frames::Base::RequestId;
			using SelfPendingRequests = PendingRequests<Frames::World::Models::ResponseVariant, RequestId>;
			using ResponseResult      = SelfPendingRequests::ResponseResult;

		private:


			SelfPendingRequests pendings;

			/*
			The ProtocolSession frame state does not account for the frame scope. Therefore, depending on the rule of
			the SessionManager, a scope may be set but it may not yet have been considered incomplete here.

			*/
			Frames::FrameAccumulator<Scope::Scope::WORLD> frames_accumulator;
			RequestQueue                                  requests;

		public:

			WorldSession() {}

			BufferExistence                       has_frame() const;
			std::optional<std::vector<std::byte>> pop_complete_raw_frame();
			std::optional<Frames::EndOfFrame>     get_end_of_frame(std::span<const std::byte> new_bytes);

			void register_request(RequestId id);
			void enqueue_request(std::span<const std::byte> request);

			std::optional<std::vector<std::byte>> pop_raw_request();
			std::optional<std::vector<std::byte>> pop_request_front();

			ResponseResult pop_response(RequestId id);
			ResponseResult await_response(RequestId id);

			void fail_pending_requests();

			bool deliver_response(const Frames::World::Models::ResponseVariant &response, RequestId request_id);

			void receive(std::span<const std::byte> new_bytes);
	};

	class SystemSession {
		public:

			using RequestId           = Frames::Base::RequestId;
			using SelfPendingRequests = PendingRequests<Frames::System::Models::Response::Response, RequestId>;
			using ResponseResult      = SelfPendingRequests::ResponseResult;

		private:

			SelfPendingRequests pendings;

			/*
			The ProtocolSession frame state does not account for the frame scope. Therefore, depending on the rule of
			the SessionManager, a scope may be set but it may not yet have been considered incomplete here.

			*/
			Frames::FrameAccumulator<Scope::Scope::SERVER> incoming_responses;
			RequestQueue                                   requests;

		public:

			SystemSession() {}

			BufferExistence                       has_frame() const;
			std::optional<std::vector<std::byte>> pop_complete_raw_frame();
			std::optional<Frames::EndOfFrame>     get_end_of_frame(std::span<const std::byte> new_bytes);

			void register_request(RequestId id);
			void enqueue_request(std::span<const std::byte> request);
			void add_response(std::span<const std::byte> bytes);

			std::optional<std::vector<std::byte>> pop_raw_request();
			std::optional<std::vector<std::byte>> pop_request_front();

			ResponseResult pop_response(RequestId id);
			ResponseResult await_response(RequestId id);

			void fail_pending_requests();

			bool deliver_response(const Frames::System::Models::Response::Response &response, RequestId request_id);

			void receive(std::span<const std::byte> new_bytes);
	};

	class SendingFrameState {
		private:

			std::optional<Scope::Scope> current_scope_      = std::nullopt;
			bool                        is_receiving_frame_ = false;

		public:

			SendingFrameState() {}

			std::optional<Scope::Scope> current_scope() const;

			bool is_receiving_frame() const;

			bool is_reseted() const;

			// returns feedback on whether it was reset or not (it is not reset if it was already reset)
			bool reset();

			// returns feedback on whether it actually set the new values (only works if the object has been reset)
			bool emplace(Scope::Scope new_scope);
	};

	class SimulationSessions {
		public:

			using WorldResponseResult  = WorldSession::ResponseResult;
			using SystemResponseResult = SystemSession::ResponseResult;

		private:

			class EventsQueue {
				private:

					std::deque<Frames::World::Interpreters::Models::Events::Event> events;
					inline static std::size_t constexpr MAX_SIZE = 999;

					Frames::World::Interpreters::Models::Events::Event
					to_model(const std::vector<std::byte> &raw_event_frame);

				public:

					std::size_t size() const;

					constexpr std::size_t max_size() const {
						return MAX_SIZE;
					}

					bool empty() const;

					void push(const std::vector<std::byte> &raw_event_frame);

					std::optional<Frames::World::Interpreters::Models::Events::Event> pop();
			};

			using TargetSessionToSend = std::optional<
				std::variant<std::reference_wrapper<WorldSession>, std::reference_wrapper<SystemSession>>>;


			WorldSession  world_session;
			SystemSession system_session;

			// Whenever an event becomes ready in WorldSession, it must be moved here
			EventsQueue events;

			void server_receive(std::span<const std::byte> new_bytes);

			void world_receive(std::span<const std::byte> new_bytes);

			void sync_world_requests();

			void sync_system_requests();

		public:


			// The functions for synchronizing the two sessions are defined in the session manager
			// because it was not possible to handle model parsing without workarounds
			// involving template-passed functions as well (which would add too much complexity).
			// Therefore, I chose to move the knowledge of which parsing functions should be used
			// precisely to the class that defines the semantics (World & Server).


			// The two synchronization functions have similar behavior. To make use of incoming_responses,
			// comments made in sync_world_requests, outside the parsing part, should also be understood
			// as documentation for that specific part in sync_server_requests as well


			template <Scope::Scope scope> void receive(std::span<const std::byte> new_bytes) {
				if constexpr (scope == Scope::Scope::SERVER) {
					server_receive(new_bytes);
					sync_system_requests();
					return;
				} else if constexpr (scope == Scope::Scope::WORLD) {
					world_receive(new_bytes);
					sync_world_requests();
					return;
				}
				std::unreachable();
			}

			template <Scope::Scope scope> BufferExistence has_frame() {
				if constexpr (scope == Scope::Scope::SERVER) {
					return system_session.has_frame();
				} else if constexpr (scope == Scope::Scope::WORLD) {
					return world_session.has_frame();
				}
				KShared::Functional::unreachable_or_throw();
			}

			template <Scope::Scope scope>
			std::optional<Frames::EndOfFrame> get_end_of_frame_with_new_bytes(std::span<const std::byte> new_bytes) {
				if constexpr (scope == Scope::Scope::SERVER) {
					return system_session.get_end_of_frame(new_bytes);
				} else if constexpr (scope == Scope::Scope::WORLD) {
					return world_session.get_end_of_frame(new_bytes);
				}
				KShared::Functional::unreachable_or_throw();
			}

			// doesn't block caller thread. If it has response, send, if it doesn't have, doesn't send

			WorldResponseResult pop_world_response(Frames::World::RequestId id);

			// doesn't block caller thread. If it has response, send, if it doesn't have, doesn't send
			SystemResponseResult pop_system_response(Frames::Base::RequestId id);

			// block the thread until the response arrives (stops if it reaches timeout)
			WorldResponseResult await_world_response(Frames::World::RequestId id);

			// block the thread until the response arrives (stops if it reaches timeout)
			SystemResponseResult await_system_response(Frames::Base::RequestId id);

			void fail_pending_requests();

			SimulationSessions() {}

			void register_world_request(Frames::Base::RequestId id);

			void register_system_request(Frames::Base::RequestId id);

			void enqueue_world_request(std::span<const std::byte> new_bytes);

			void enqueue_system_request(std::span<const std::byte> new_bytes);

			std::optional<std::vector<std::byte>> pop_world_request_front();

			std::optional<std::vector<std::byte>> pop_system_request_front();

			std::optional<Frames::World::Interpreters::Models::Events::Event> pop_event();

			constexpr std::size_t max_events_size() const {
				return events.max_size();
			}
	};

	class GenericRawFrame {
		private:

			std::optional<std::vector<std::byte>> frame;
			std::optional<Scope::Scope>           scope;

		public:

			bool constexpr has_value() const {
				return frame.has_value();
			}

			std::optional<std::vector<std::byte>> copy_frame() const;

			const std::optional<std::vector<std::byte>> &see_frame() const;

			std::optional<Scope::Scope> see_scope() const;

			GenericRawFrame() {}

			bool emplace(const std::vector<std::byte> &raw_frame, Scope::Scope scope);

			GenericRawFrame(const std::vector<std::byte> &raw_frame, Scope::Scope scope);

			operator bool() const noexcept;
	};

	class SessionManager {
		public:


			using WorldResponseResult  = WorldSession::ResponseResult;
			using SystemResponseResult = SystemSession::ResponseResult;

		private:

			SendingFrameState  receiving_frame_state;
			SimulationSessions sessions;

			// returns whether it set the scope or not
			bool set_current_scope(std::byte byte);

			template <KShared::Binary::ByteRange T> bool set_current_scope(const T &bytes) {
				return set_current_scope(bytes[0]);
			}

			bool set_current_scope(std::span<const std::byte> bytes);

			bool receive_on_current_scoped_session(std::span<const std::byte> bytes);

			// look only at the buffer. If it returns null, it means there was no current scope
			std::optional<BufferExistence> has_frame_on_current_scoped_session();


		public:

			void receive(std::span<const std::byte> bytes);

			// doesn't block caller thread. If it has response, send, if it doesn't have, doesn't send


			WorldResponseResult pop_world_response(Frames::World::RequestId id);

			// doesn't block caller thread. If it has response, send, if it doesn't have, doesn't send


			SystemResponseResult pop_system_response(Frames::Base::RequestId id);

			WorldResponseResult await_world_response(Frames::World::RequestId id);

			SystemResponseResult await_system_response(Frames::Base::RequestId id);

			void register_world_request(Frames::World::RequestId id);

			void register_system_request(Frames::Base::RequestId id);

			SessionManager() {}

			void fail_pending_requests();

			void enqueue_world_request(std::span<const std::byte> new_request);

			void enqueue_system_request(std::span<const std::byte> new_request);

			std::optional<std::vector<std::byte>> pop_world_request_front();

			std::optional<std::vector<std::byte>> pop_system_request_front();

			GenericRawFrame pop_request_front();

			std::optional<Frames::World::Interpreters::Models::Events::Event> pop_event();
	};


} // namespace Karkinolution::Networking::ClientSide::Protocol