#include "karkinolution/networking/client_side/client/protocol/event_receiver_slot.hpp"

#include "karkinolution/networking/client_side/error.hpp"

#include <utility>

namespace Karkinolution::Networking::ClientSide::Protocol {

	EventReceiverSlot::EventReceiverSlot(Protocol::EventReceiver &&value)
		: value_(std::move(value))
		, has_constructed(true) {}

	EventReceiverSlot::EventReceiverSlot()
		: value_(std::nullopt) {}

	void EventReceiverSlot::construct(Protocol::EventReceiver &&value) {
		if (has_constructed) [[unlikely]] {
			throw ClientError{"EventReceiverSlot::construct called while has_constructed = true"};
		}
		value_.emplace(std::move(value));
		has_constructed = true;
	}

	bool EventReceiverSlot::has_value() const {
		if (!has_constructed) [[unlikely]] {
			throw ClientError{"EventReceiverSlot::has_value called while has_constructed = false"};
		}
		return value_.has_value();
	}

	Protocol::EventReceiver EventReceiverSlot::take() {
		if (!has_constructed) [[unlikely]] {
			throw ClientError{"EventReceiverSlot::take called while has_constructed = false"};
		}
		if (!value_.has_value()) [[unlikely]] {
			throw ClientError{"EventReceiverSlot has already been taken"};
		}

		auto v = std::move(value_.value());
		value_.reset();
		return v;
	}

} // namespace Karkinolution::Networking::ClientSide::Protocol
