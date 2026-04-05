/**
 * @file spsc_queue.h
 * @brief Lock-free Single Producer Single Consumer ring buffer
 *
 * Design
 * ──────
 * • Power-of-2 ring buffer allocated once on construction. Index wraparound
 *   via bitmask (head_ & mask_) — avoids expensive modulo on every op.
 *
 * • head_ (written only by consumer) and tail_ (written only by producer)
 *   each live on their own 64-byte cache line (alignas(64)).  Without this
 *   every push invalidates the consumer's cache line and vice-versa —
 *   "false sharing" — which serialises the two cores even with no lock.
 *
 * • Ordering: producer writes the element THEN does a release-store on
 *   tail_; consumer does an acquire-load on tail_ THEN reads the element.
 *   The acquire/release pair is the sole synchronisation primitive — no
 *   mutex, no condition variable, no kernel transition.
 *
 * • Backpressure: tight spin for ~64 iterations (stays in L1 cache), then
 *   std::this_thread::yield() to let the OS schedule other work.  Never
 *   parks the thread in the kernel.
 *
 * • finish() does a release-store on finished_ so the consumer is
 *   guaranteed to see all pushes that happened-before finish().
 */

#ifndef ALGOEDGE_SPSC_QUEUE_H
#define ALGOEDGE_SPSC_QUEUE_H

#include <atomic>
#include <memory>
#include <thread>
#include <stdexcept>
#include <cstddef>   // std::byte
#include <new>       // placement new
#include <utility>   // std::forward, std::move
#include <type_traits> // std::aligned_storage

namespace AlgoEdge {

template<typename T>
class SPSCQueue {
public:
    /**
     * @brief Construct the queue.
     * @param capacity Desired minimum capacity. Rounded up to next power of 2.
     */
    explicit SPSCQueue(size_t capacity) {
        if (capacity == 0)
            throw std::invalid_argument("SPSCQueue: capacity must be > 0");

        // Round up to next power of two so we can use bitmask wraparound
        size_t cap = 1;
        while (cap < capacity) cap <<= 1;
        capacity_ = cap;
        mask_     = cap - 1;

        // Allocate raw aligned storage — slots are never default-constructed.
        // push() constructs via placement new; pop() destroys via ~T().
        // This works for any T, including those with no default constructor.
        storage_ = static_cast<std::byte*>(
            ::operator new(cap * sizeof(T), std::align_val_t{alignof(T)})
        );
        buffer_ = reinterpret_cast<T*>(storage_);
    }

    // Non-copyable, non-movable (owns the raw buffer and atomic state)
    SPSCQueue(const SPSCQueue&)            = delete;
    SPSCQueue& operator=(const SPSCQueue&) = delete;

    ~SPSCQueue() {
        // Destroy any elements still in the queue (producer done, consumer not
        // yet drained), then release the raw storage.
        if (buffer_) {
            size_t head = head_.load(std::memory_order_relaxed);
            size_t tail = tail_.load(std::memory_order_relaxed);
            while (head != tail) {
                buffer_[head & mask_].~T();
                ++head;
            }
            ::operator delete(storage_, std::align_val_t{alignof(T)});
        }
    }

    // ── Producer API ─────────────────────────────────────────────────────────

    /**
     * @brief Push by copy. Spins until space is available or queue is finished.
     * @return false if finish() was called before space became available.
     */
    bool push(const T& item) {
        return push_impl(item);
    }

    /**
     * @brief Push by move. Spins until space is available or queue is finished.
     * @return false if finish() was called before space became available.
     */
    bool push(T&& item) {
        return push_impl(std::move(item));
    }

    /**
     * @brief Signal end of production.
     *
     * Release-store ensures all prior pushes are visible to the consumer
     * before it observes finished_ == true.
     */
    void finish() {
        finished_.store(true, std::memory_order_release);
    }

    // ── Consumer API ─────────────────────────────────────────────────────────

    /**
     * @brief Pop one element. Spins until an element is available or the
     *        queue is both finished and empty.
     * @return false when the queue is drained and finish() has been called.
     */
    bool pop(T& item) {
        const size_t head = head_.load(std::memory_order_relaxed);

        for (size_t spin = 0; ; ++spin) {
            // Acquire-load on tail_ pairs with the release-store in push_impl,
            // guaranteeing we see the fully-written element.
            const size_t tail = tail_.load(std::memory_order_acquire);

            if (head != tail) {
                // Data available — move out then explicitly destroy the slot
                item = std::move(buffer_[head & mask_]);
                buffer_[head & mask_].~T();
                // Release-store: producer must see updated head before it
                // concludes space is available
                head_.store(head + 1, std::memory_order_release);
                return true;
            }

            // Queue appears empty — check if producer is done
            if (finished_.load(std::memory_order_acquire)) {
                // Re-check tail after the acquire load on finished_ to handle
                // the race where the last push happened just before finish()
                if (tail_.load(std::memory_order_acquire) != head)
                    continue;   // items snuck in — loop back
                return false;   // truly empty and finished
            }

            // Backpressure: spin briefly, then yield to avoid starving other
            // threads (important on hyperthreaded / single-core systems)
            if (spin < 64)
                __builtin_ia32_pause(); // CPU hint: "I'm spinning, relax"
            else
                std::this_thread::yield();
        }
    }

    // ── Utility ──────────────────────────────────────────────────────────────

    bool isFinished() const {
        return finished_.load(std::memory_order_acquire);
    }

    /** Approximate — not synchronised across threads */
    bool isEmpty() const {
        return tail_.load(std::memory_order_acquire) ==
               head_.load(std::memory_order_acquire);
    }

    /** Approximate — not synchronised across threads */
    bool isFull() const {
        const size_t tail = tail_.load(std::memory_order_relaxed);
        const size_t head = head_.load(std::memory_order_acquire);
        return (tail - head) >= capacity_;
    }

    /** Approximate — not synchronised across threads */
    size_t size() const {
        const size_t tail = tail_.load(std::memory_order_acquire);
        const size_t head = head_.load(std::memory_order_acquire);
        return tail - head;
    }

    size_t capacity() const { return capacity_; }

private:
    // ── Cache-line layout ────────────────────────────────────────────────────
    //
    // head_    — written only by consumer, read by producer to check space
    // tail_    — written only by producer, read by consumer to check data
    //
    // Placing each on its own 64-byte cache line eliminates false sharing:
    // the producer core never invalidates the consumer's cache line and
    // vice-versa.

    alignas(64) std::atomic<size_t> head_{0};
    alignas(64) std::atomic<size_t> tail_{0};
    alignas(64) std::atomic<bool>   finished_{false};

    // Raw storage — T is never default-constructed.
    // push_impl() constructs via placement new; pop() destroys via ~T().
    std::byte* storage_ {nullptr};
    T*         buffer_  {nullptr};
    size_t     capacity_{0};
    size_t     mask_    {0};

    // ── Internal push implementation ─────────────────────────────────────────

    template<typename U>
    bool push_impl(U&& item) {
        const size_t tail = tail_.load(std::memory_order_relaxed);

        for (size_t spin = 0; ; ++spin) {
            // Acquire-load on head_ pairs with the consumer's release-store,
            // ensuring we see all pops that happened before this point.
            const size_t head = head_.load(std::memory_order_acquire);

            if (tail - head < capacity_) {
                // Space available — construct in-place then advance tail.
                // Placement new: no default construction, no copy if U is T&&.
                new (buffer_ + (tail & mask_)) T(std::forward<U>(item));
                // Release-store: consumer must see the constructed element
                // before it sees the updated tail.
                tail_.store(tail + 1, std::memory_order_release);
                return true;
            }

            if (finished_.load(std::memory_order_relaxed))
                return false;

            if (spin < 64)
                __builtin_ia32_pause();
            else
                std::this_thread::yield();
        }
    }
};

} // namespace AlgoEdge

#endif // ALGOEDGE_SPSC_QUEUE_H
