#pragma once

#include "karkinolution/networking/client_side/client/protocol/events_queue.hpp"

#include <optional>

namespace Karkinolution {
	namespace Networking {
		namespace ClientSide {
			namespace Protocol {
				// Not thread-safe because the client should never touch this directly; it should only
				// make it available for a caller to take. Every method other than construct fails if
				// the slot has not been constructed yet. There are two ways to construct it: at object
				// construction time, or afterward via construct(). Calling construct() throws if it has
				// already been constructed.
				class EventReceiverSlot {
					private:

						std::optional<Protocol::EventReceiver> value_;
						// Ensures the slot can only be constructed once.
						bool has_constructed = false;

					public:

						explicit EventReceiverSlot(Protocol::EventReceiver &&value);
						EventReceiverSlot();

						void construct(Protocol::EventReceiver &&value);

						bool has_value() const;

						// Not idempotent; throws if already taken.
						Protocol::EventReceiver take();
				};
			} // namespace Protocol
		} // namespace ClientSide
	} // namespace Networking
} // namespace Karkinolution
