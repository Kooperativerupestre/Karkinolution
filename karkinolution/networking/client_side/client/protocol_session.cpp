// Routine request and response messages use Trace because normal application flows can emit them hundreds of times,
// flooding logs with information that is usually unnecessary; Trace keeps them available for detailed logging.
#include "karkinolution/networking/client_side/client/protocol_session.hpp"

#include "karkinolution/logger.hpp"
#include "karkinolution/networking/frame/base/contract.hpp"
#include "karkinolution/networking/frame/world/core_aliases.hpp"
#include "karkinolution/networking/frame/world/models.hpp"
#include "shared/functional/unreachable_or_throw.hpp"

#include <format>

namespace Karkinolution::Networking::ClientSide::Protocol {

	BufferExistence WorldSession::has_frame() const {
		return frames_accumulator.has_frame();
	}

	std::optional<std::vector<std::byte>> WorldSession::pop_complete_raw_frame() {
		return frames_accumulator.pop_frame();
	}

	std::optional<Frames::EndOfFrame> WorldSession::get_end_of_frame(std::span<const std::byte> new_bytes) {
		return frames_accumulator.get_end_of_frame(new_bytes);
	}

	void WorldSession::register_request(RequestId id) {
		if (!pendings.add_request(id)) {
			throw ClientError(std::format("Request ID {} is already pending", id));
		}
	}

	void WorldSession::enqueue_request(std::span<const std::byte> request) {
		requests.add(request);
	}

	std::optional<std::vector<std::byte>> WorldSession::pop_raw_request() {
		return requests.pop_front();
	}

	std::optional<std::vector<std::byte>> WorldSession::pop_request_front() {
		return requests.pop_front();
	}

	WorldSession::ResponseResult WorldSession::pop_response(RequestId id) {
		return pendings.pop_response(id);
	}

	WorldSession::ResponseResult WorldSession::await_response(RequestId id) {
		return pendings.await_response(id);
	}

	void WorldSession::fail_pending_requests() {
		pendings.fail_all_by_disconnection();
	}

	bool WorldSession::deliver_response(const Frames::World::Models::ResponseVariant &response, RequestId request_id) {
		return pendings.add_response(response, request_id);
	}

	void WorldSession::receive(std::span<const std::byte> new_bytes) {
		if (!frames_accumulator.add(new_bytes)) {
			throw ClientError("Client response frame buffer overflow");
		}
	}

	BufferExistence SystemSession::has_frame() const {
		return incoming_responses.has_frame();
	}

	std::optional<std::vector<std::byte>> SystemSession::pop_complete_raw_frame() {
		return incoming_responses.pop_frame();
	}

	std::optional<Frames::EndOfFrame> SystemSession::get_end_of_frame(std::span<const std::byte> new_bytes) {
		return incoming_responses.get_end_of_frame(new_bytes);
	}

	void SystemSession::register_request(RequestId id) {
		if (!pendings.add_request(id)) {
			throw ClientError(std::format("Request ID {} is already pending", id));
		}
	}

	void SystemSession::enqueue_request(std::span<const std::byte> request) {
		requests.add(request);
	}

	std::optional<std::vector<std::byte>> SystemSession::pop_raw_request() {
		return requests.pop_front();
	}

	std::optional<std::vector<std::byte>> SystemSession::pop_request_front() {
		return requests.pop_front();
	}

	SystemSession::ResponseResult SystemSession::pop_response(RequestId id) {
		return pendings.pop_response(id);
	}

	SystemSession::ResponseResult SystemSession::await_response(RequestId id) {
		return pendings.await_response(id);
	}

	void SystemSession::fail_pending_requests() {
		pendings.fail_all_by_disconnection();
	}

	bool SystemSession::deliver_response(const Frames::System::Models::Response::Response &response,
										 RequestId                                         request_id) {
		return pendings.add_response(response, request_id);
	}

	void SystemSession::receive(std::span<const std::byte> new_bytes) {
		if (!incoming_responses.add(new_bytes)) {
			throw ClientError("Client response frame buffer overflow");
		}
	}

	std::optional<Scope::Scope> SendingFrameState::current_scope() const {
		return current_scope_;
	}

	bool SendingFrameState::is_receiving_frame() const {
		return is_receiving_frame_;
	}

	bool SendingFrameState::is_reseted() const {
		return !current_scope_ || !is_receiving_frame_;
	}

	bool SendingFrameState::reset() {
		if (is_reseted()) {
			return false;
		}

		current_scope_      = std::nullopt;
		is_receiving_frame_ = false;
		return true;
	}

	bool SendingFrameState::emplace(Scope::Scope new_scope) {
		if (!is_reseted()) {
			return false;
		}
		current_scope_      = new_scope;
		is_receiving_frame_ = true;
		return true;
	}

	void SimulationSessions::server_receive(std::span<const std::byte> new_bytes) {
		system_session.receive(new_bytes);
	}

	void SimulationSessions::world_receive(std::span<const std::byte> new_bytes) {
		world_session.receive(new_bytes);
	}

	void SimulationSessions::sync_world_requests() {
		while (const auto raw_frame = world_session.pop_complete_raw_frame()) {
			assert(raw_frame);

			const auto type = Frames::World::Parser::Internal::get_type(raw_frame.value());

			if (type == Frames::World::BinaryTypes::Event) {
				events.push(raw_frame.value());
				continue;
			}

			// This std::optional does not have optional semantics; it only serves
			// to allow us to decide its type below in the parsing checks
			// if no throw occurs, this variable should have a value
			std::optional<Frames::World::Models::ResponseVariant> response = std::nullopt;

			if (type == Frames::World::BinaryTypes::Response) {
				response.emplace(Frames::World::Parser::parse_response_frame(raw_frame.value()));
			} else if (type == Frames::World::BinaryTypes::Error) {
				response.emplace(Frames::World::Parser::parse_error_frame(raw_frame.value()));
			} else {
				throw ClientError("Client received a request frame from the server");
			}

			assert(response.has_value());

			Frames::World::RequestId request_id;

			if (type == Frames::World::BinaryTypes::Response) {
				request_id = std::get<Frames::World::Models::Response::Response>(response.value()).get_request_id();
			} else if (type == Frames::World::BinaryTypes::Error) {
				request_id = std::get<Frames::World::Models::Error::Error>(response.value()).get_request_id();
			} else {
				KShared::Functional::unreachable_or_throw();
			}
			const auto added = world_session.deliver_response(response.value(), request_id);
			if (!added) {
				logger.log<LogLevel::Warning>(
					std::format("Client discarded world response for request {} because it could not be delivered",
								request_id));
			} else {
				logger.log<LogLevel::Trace>(
					std::format("Client received world {} for request {} ({} bytes)",
								type == Frames::World::BinaryTypes::Response ? "response" : "error",
								request_id,
								raw_frame->size()));
			}
		}
	}

	void SimulationSessions::sync_system_requests() {
		while (const auto raw_frame = system_session.pop_complete_raw_frame()) {
			assert(raw_frame);

			const auto type = Frames::System::Parser::Internal::get_type(raw_frame.value());

			std::optional<Frames::System::Models::Response::Response> response = std::nullopt;

			if (type == Frames::System::Type::Response) {
				response.emplace(Frames::System::Parser::parse_system_output_frame(raw_frame.value()));
			} else {
				throw ClientError("Client received a request frame from the server");
			}

			assert(response.has_value());
			const auto added = system_session.deliver_response(response.value(), response->get_call_id());
			if (!added) {
				logger.log<LogLevel::Warning>(
					std::format("Client discarded system response for call {} because it could not be delivered",
								response->get_call_id()));
			} else {
				logger.log<LogLevel::Trace>(std::format("Client received system response for call {} ({} bytes)",
														response->get_call_id(),
														raw_frame->size()));
			}
		}
	}

	SimulationSessions::WorldResponseResult SimulationSessions::pop_world_response(Frames::World::RequestId id) {
		return world_session.pop_response(id);
	}

	SimulationSessions::SystemResponseResult SimulationSessions::pop_system_response(Frames::Base::RequestId id) {
		return system_session.pop_response(id);
	}

	SimulationSessions::WorldResponseResult SimulationSessions::await_world_response(Frames::World::RequestId id) {
		return world_session.await_response(id);
	}

	SimulationSessions::SystemResponseResult SimulationSessions::await_system_response(Frames::Base::RequestId id) {
		return system_session.await_response(id);
	}

	void SimulationSessions::fail_pending_requests() {
		system_session.fail_pending_requests();
		world_session.fail_pending_requests();
	}

	void SimulationSessions::register_world_request(Frames::Base::RequestId id) {
		return world_session.register_request(id);
	}

	void SimulationSessions::register_system_request(Frames::Base::RequestId id) {
		return system_session.register_request(id);
	}

	void SimulationSessions::enqueue_world_request(std::span<const std::byte> new_bytes) {
		return world_session.enqueue_request(new_bytes);
	}

	void SimulationSessions::enqueue_system_request(std::span<const std::byte> new_bytes) {
		return system_session.enqueue_request(new_bytes);
	}

	std::optional<std::vector<std::byte>> SimulationSessions::pop_world_request_front() {
		return world_session.pop_request_front();
	}

	std::optional<std::vector<std::byte>> SimulationSessions::pop_system_request_front() {
		return system_session.pop_request_front();
	}

	std::optional<std::vector<std::byte>> GenericRawFrame::copy_frame() const {
		return frame;
	}

	const std::optional<std::vector<std::byte>> &GenericRawFrame::see_frame() const {
		return frame;
	}

	std::optional<Scope::Scope> GenericRawFrame::see_scope() const {
		return scope;
	}

	bool GenericRawFrame::emplace(const std::vector<std::byte> &raw_frame, Scope::Scope scope) {
		if (has_value()) {
			return false;
		}

		frame = raw_frame;
		scope = scope;
		return true;
	}

	GenericRawFrame::GenericRawFrame(const std::vector<std::byte> &raw_frame, Scope::Scope scope)
		: frame(raw_frame)
		, scope(scope) {}

	GenericRawFrame::operator bool() const noexcept {
		return has_value();
	}

	bool SessionManager::set_current_scope(std::byte byte) {
		Scope::Scope scope = Scope::Parser::get_type(byte);
		return receiving_frame_state.emplace(scope);
	}

	bool SessionManager::set_current_scope(std::span<const std::byte> bytes) {
		return set_current_scope(bytes[0]);
	}

	bool SessionManager::receive_on_current_scoped_session(std::span<const std::byte> bytes) {
		if (!receiving_frame_state.current_scope()) {
			return false;
		}

		switch (receiving_frame_state.current_scope().value()) {
			case Scope::Scope::SERVER:
				sessions.receive<Scope::Scope::SERVER>(bytes);
				break;

			case Scope::Scope::WORLD:
				sessions.receive<Scope::Scope::WORLD>(bytes);
				break;

			default:
				KShared::Functional::unreachable_or_throw();
		}

		return true;
	}

	std::optional<BufferExistence> SessionManager::has_frame_on_current_scoped_session() {
		if (!receiving_frame_state.is_receiving_frame()) {
			return std::nullopt;
		}

		switch (receiving_frame_state.current_scope().value()) {
			case Scope::Scope::SERVER:
				return sessions.has_frame<Scope::Scope::SERVER>();
			case Scope::Scope::WORLD:
				return sessions.has_frame<Scope::Scope::WORLD>();
			default:
				KShared::Functional::unreachable_or_throw();
		}
	}

	void SessionManager::receive(std::span<const std::byte> bytes) {
		if (bytes.empty()) {
			return;
		}

		if (!receiving_frame_state.is_receiving_frame()) {
			// The first byte of an inbound frame indicates the target scope (SERVER or WORLD).
			// We consume this scope byte to establish routing, and slice it off with subspan(1)
			// so that downstream session parsers receive pure frame bytes.
			set_current_scope(bytes);
			bytes = bytes.subspan(1);
			if (bytes.empty()) {
				return;
			}
		}

		assert(!receiving_frame_state.is_reseted());

		std::optional<Frames::EndOfFrame> end_of_frame;

		switch (receiving_frame_state.current_scope().value()) {
			case Scope::Scope::SERVER:
				end_of_frame = sessions.get_end_of_frame_with_new_bytes<Scope::Scope::SERVER>(bytes);
				break;
			case Scope::Scope::WORLD:
				end_of_frame = sessions.get_end_of_frame_with_new_bytes<Scope::Scope::WORLD>(bytes);
				break;

			default:
				KShared::Functional::unreachable_or_throw();
		}

		// if the frame does not end even with the new bytes, then it is safe to add the new bytes
		if (!end_of_frame) {
			receive_on_current_scoped_session(bytes);
			if (has_frame_on_current_scoped_session() == BufferExistence::YES) {
				receiving_frame_state.reset();
				return;
			}
			return;
		}

		if (end_of_frame->place == Frames::PlacesOfEndOfFrame::NEW_BYTES) {
			receive_on_current_scoped_session(bytes.first(end_of_frame->index));
			receiving_frame_state.reset();

			if (end_of_frame->index < bytes.size()) {
				receive(bytes.subspan(end_of_frame->index));
			}
		} else {
			receiving_frame_state.reset();
			return receive(bytes);
		}
	}

	SessionManager::WorldResponseResult SessionManager::pop_world_response(Frames::World::RequestId id) {
		return sessions.pop_world_response(id);
	}

	SessionManager::SystemResponseResult SessionManager::pop_system_response(Frames::Base::RequestId id) {
		return sessions.pop_system_response(id);
	}

	SessionManager::WorldResponseResult SessionManager::await_world_response(Frames::World::RequestId id) {
		return sessions.await_world_response(id);
	}

	SessionManager::SystemResponseResult SessionManager::await_system_response(Frames::Base::RequestId id) {
		return sessions.await_system_response(id);
	}

	void SessionManager::register_world_request(Frames::World::RequestId id) {
		return sessions.register_world_request(id);
	}

	void SessionManager::register_system_request(Frames::Base::RequestId id) {
		return sessions.register_system_request(id);
	}

	void SessionManager::fail_pending_requests() {
		sessions.fail_pending_requests();
	}

	void SessionManager::enqueue_world_request(std::span<const std::byte> new_request) {
		return sessions.enqueue_world_request(new_request);
	}

	void SessionManager::enqueue_system_request(std::span<const std::byte> new_request) {
		return sessions.enqueue_system_request(new_request);
	}

	std::optional<std::vector<std::byte>> SessionManager::pop_world_request_front() {
		return sessions.pop_world_request_front();
	}

	std::optional<std::vector<std::byte>> SessionManager::pop_system_request_front() {
		return sessions.pop_system_request_front();
	}

	GenericRawFrame SessionManager::pop_request_front() {
		const auto world_request = pop_world_request_front();

		if (world_request) {
			return GenericRawFrame(world_request.value(), Scope::Scope::WORLD);
		}

		const auto system_request = pop_system_request_front();

		if (system_request) {
			return GenericRawFrame(system_request.value(), Scope::Scope::SERVER);
		}

		return GenericRawFrame();
	}

	Frames::World::Interpreters::Models::Events::Event
	SimulationSessions::EventsQueue::to_model(const std::vector<std::byte> &raw_event_frame) {
		const auto parsed_event = Frames::World::Parser::parse_event_frame(raw_event_frame);

		const auto sub_type = parsed_event.get_sub_type();
		if (sub_type == Frames::World::EventSubTypes::DeathEvent) {
			return Frames::World::Interpreters::DSI::Event::deserialize(
				Frames::World::Interpreters::Models::Events::Kind::DEATH,
				parsed_event.get_payload());
		}

		std::unreachable();
	}

	std::size_t SimulationSessions::EventsQueue::size() const {
		return events.size();
	}

	bool SimulationSessions::EventsQueue::empty() const {
		return events.empty();
	}

	void SimulationSessions::EventsQueue::push(const std::vector<std::byte> &raw_event_frame) {
		if (events.size() >= MAX_SIZE) {
			throw KShared::Errors::OverflowError{
				"WorldSession::EventsQueue::push called and exceeded the max size of the que. (Client-side)"};
		}

		events.push_back(to_model(raw_event_frame));
	}

	std::optional<Frames::World::Interpreters::Models::Events::Event> SimulationSessions::EventsQueue::pop() {
		if (events.empty()) {
			return std::nullopt;
		}

		auto event = events.front();
		events.pop_front();
		return event;
	}

	std::optional<Frames::World::Interpreters::Models::Events::Event> SimulationSessions::pop_event() {
		return events.pop();
	}

	std::optional<Frames::World::Interpreters::Models::Events::Event> SessionManager::pop_event() {
		return sessions.pop_event();
	}

} // namespace Karkinolution::Networking::ClientSide::Protocol
