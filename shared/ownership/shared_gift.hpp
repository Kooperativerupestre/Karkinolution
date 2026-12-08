#pragma once

#include "shared/functional/optional_reference.hpp"

#include <chrono>
#include <mutex>
#include <optional>
#include <shared/ownership/gift_errors.hpp>
#include <shared_mutex>
#include <type_traits>
#include <utility>

namespace KShared {
	namespace Ownership {
		template <typename T> class [[deprecated("SharedGift is not ready yet")]] SharedGift;

		template <typename T> class [[deprecated("SharedGift is not ready yet")]] SharedReaderLease {
				friend SharedGift<std::remove_const_t<T>>;

			private:

				Functional::OptionalReference<T>          ref_;
				std::shared_lock<std::shared_timed_mutex> lock_;
				const SharedGift<std::remove_const_t<T>> &original_gift_;

				SharedReaderLease(const SharedGift<std::remove_const_t<T>> &original_gift,
								  T                                        &ref,
								  std::shared_timed_mutex                  &mutex)

					: original_gift_(original_gift)
					, ref_(ref)
					, lock_(mutex) {}


			public:

				SharedReaderLease(SharedReaderLease &&other) noexcept
					: ref_(std::move(other.ref_))
					, lock_(std::move(other.lock_))
					, original_gift_(other.original_gift_) {}

				SharedReaderLease(const SharedReaderLease &)            = delete;
				SharedReaderLease &operator=(const SharedReaderLease &) = delete;
				SharedReaderLease &operator=(SharedReaderLease &&)      = delete;

				const T &get() const {
					if (!ref_.has_reference()) {
						throw BadGiftAccess(
							"SharedGiftReaderLease::get() called on a lease that has already been returned");
					}
					return ref_.get();
				}

				bool has_gift() const {
					return ref_.has_reference();
				}

				bool release();

				const T* operator->() {
					return ref_.get();
				}

				~SharedReaderLease();
		};

		template <typename T> class [[deprecated("SharedGift is not ready yet")]] SharedWriterLease {
				friend SharedGift<std::remove_const_t<T>>;

			private:

				std::unique_lock<std::shared_timed_mutex> lock_;

				const SharedGift<std::remove_const_t<T>> &original_gift_;
				Functional::OptionalReference<T>          ref_;

				SharedWriterLease(const SharedGift<std::remove_const_t<T>>   &original_gift,
								  std::unique_lock<std::shared_timed_mutex> &&lock,
								  T                                          &ref)
					: lock_{std::move(lock)}
					, original_gift_(original_gift)
					, ref_(ref) {}

			public:

				SharedWriterLease(SharedWriterLease &&other) noexcept
					: lock_(std::move(other.lock_))
					, original_gift_(other.original_gift_)
					, ref_(std::move(other.ref_)) {}

				bool release();

				T &get() {
					if (!ref_.has_reference()) {
						throw BadGiftAccess(
							"SharedGiftWriterLease::get() called on a lease that has already been returned");
					}
					return ref_.get();
				}

				T* operator->() {
					return ref_.get();
				}

				bool has_gift() const {
					return ref_.has_reference();
				}

				~SharedWriterLease();
		};

		// SharedGift is intended for situations where multiple readers and multiple writers are needed,
		// while preventing simultaneous writes, deadlocks, and starvation.

		// Note: This is only a class skeleton. It is not ready for use and does not implement all the promised
		// features.
		// TODO: Complete the class.

		template <typename T> class [[deprecated("SharedGift is not ready yet")]] SharedGift {
			private:

				T value;

				mutable std::shared_timed_mutex mutex;

				// Idempotent.
				template <typename GiftType> void give_back(SharedReaderLease<GiftType> &gift_lease) const {
					static_assert(std::is_same_v<T, std::remove_const_t<GiftType>>);

					assert(&gift_lease.original_gift_ == this && "give_back called with a lease from another gift");
					if (!gift_lease.has_gift()) {
						gift_lease.ref_.reset();
						gift_lease.lock_.unlock();
					}
				}

				// Idempotent.
				template <typename GiftType> void give_back(SharedWriterLease<GiftType> &gift_lease) const {
					static_assert(std::is_same_v<T, std::remove_const_t<GiftType>>);
					assert(&gift_lease.original_gift_ == this && "give_back called with a lease from another gift");
					if (!gift_lease.has_gift()) {
						gift_lease.ref_.reset();
						gift_lease.lock_.unlock();
					}
				}

			public:

				SharedGift(const SharedGift &)      = delete;
				SharedGift &operator=(SharedGift &) = delete;

				// Attempts to acquire a writer lock immediately, without waiting. Throws an exception if unavailable.
				SharedWriterLease<T> take_writer() {
					std::unique_lock lock{mutex, std::try_to_lock};

					if (!lock.owns_lock()) {
						throw BadGiftAccess("SharedGift::take_writer called while the gift is busy");
					}
					return SharedWriterLease<T>{*this, std::move(lock), value};
				}

				// Attempts to acquire a writer lock. Returns nullopt if unavailable.
				std::optional<SharedWriterLease<T>> try_take_writer() {
					std::unique_lock lock{mutex, std::try_to_lock};
					if (!lock.owns_lock()) {
						return std::nullopt;
					}
					return SharedWriterLease<T>{*this, std::move(lock), value};
				}

				SharedWriterLease<T> await_and_take_writer() {
					std::unique_lock lock{mutex};

					return SharedWriterLease<T>{*this, std::move(lock), value};
				}

				std::optional<SharedWriterLease<T>>
				await_and_take_writer(std::chrono::seconds timeout = std::chrono::seconds{5}) {
					std::unique_lock lock{mutex, std::defer_lock};

					if (!lock.try_lock_for(timeout)) {
						return std::nullopt;
					}

					return SharedWriterLease<T>(*this, std::move(lock), value);
				}

				SharedReaderLease<T> take_reader() {

					return SharedReaderLease<T>{*this, mutex, value};
				}
		};
	} // namespace Ownership
} // namespace KShared
