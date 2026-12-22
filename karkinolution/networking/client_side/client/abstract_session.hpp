#pragma once
#include <karkinolution/networking/client_side/client/pending_request.hpp>
#include <karkinolution/networking/client_side/client/request_queue.hpp>
#include <karkinolution/networking/frame/analyzer.hpp>
#include <karkinolution/networking/frame/frame_accumulator.hpp>
#include <karkinolution/networking/response_queue.hpp>
#include <karkinolution/networking/scope/layout.hpp>
#include <optional>

namespace Karkinolution::Testing::Brokers::Networking {
	class ClientAccess;
} // namespace Karkinolution::Testing::Brokers::Networking

namespace Karkinolution::Networking::ClientSide::Protocol {
	using BufferExistence = Frames::FrameExistence;

	// AbstractSession provides a way of synchronize pending request responses and raw requests
	template <typename Response, Scope::Scope scope> class AbstractSession {
			friend class Karkinolution::Testing::Brokers::Networking::ClientAccess;


		public:

			using RequestId           = Frames::Base::RequestId;
			using SelfPendingRequests = PendingRequests<Response, RequestId>;
			using ResponseResult      = SelfPendingRequests::ResponseResult;

		private:


			SelfPendingRequests pendings;


			/*
			The ProtocolSession frame state does not account for the frame scope. Therefore, depending on the rule of
			the SessionManager, a scope may be set but it may not yet have been considered incomplete here.

			*/

			Frames::FrameAccumulator<scope> incoming_responses;
			RequestQueue                    requests;


		protected:

			BufferExistence has_frame_() const {
				return incoming_responses.has_frame();
			}

			std::optional<std::vector<std::byte>> pop_complete_raw_frame_() {
				return incoming_responses.pop_frame();
			}

			std::optional<Frames::EndOfFrame> get_end_of_frame_(std::span<const std::byte> new_bytes) {
				return incoming_responses.get_end_of_frame(new_bytes);
			}

		public:

			AbstractSession() {}

			void register_request(RequestId id) {
				if (!pendings.add_request(id)) {
					throw ClientError(std::format("Request ID {} is already pending", id));
				}
			}

			void enqueue_request(std::span<const std::byte> request) {
				requests.add(request);
			}

			void add_response(std::span<const std::byte> bytes);

			std::optional<std::vector<std::byte>> pop_raw_request() {
				return requests.pop_front();
			}

			std::optional<std::vector<std::byte>> pop_request_front() {
				return requests.pop_front();
			}

			ResponseResult pop_response(RequestId id) {
				return pendings.pop_response(id);
			}

			ResponseResult await_response(RequestId id) {
				return pendings.await_response(id);
			}

			void fail_pending_requests() {
				pendings.fail_all_by_disconnection();
			}

			void reset() {
				// Do not clear `pendings` here: `send_without_waiting_*` callers still need their
				// request IDs in the map to observe `RequestFailure::DISCONNECTION` via `pop_response`.
				pendings.fail_all_by_disconnection();
				incoming_responses.clear();
				requests.clear();
			}

			bool deliver_response(const Response &response, RequestId request_id) {
				return pendings.add_response(response, request_id);
			}

			void receive(std::span<const std::byte> new_bytes) {
				if (!incoming_responses.add(new_bytes)) {
					throw ClientError("Client response frame buffer overflow");
				}
			}
	};

} // namespace Karkinolution::Networking::ClientSide::Protocol