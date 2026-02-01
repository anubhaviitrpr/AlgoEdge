/**
 * @file spsc_queue.h
 * @brief Thread-safe SPSC queue for producer-consumer communication
 */

#ifndef ALGOEDGE_SPSC_QUEUE_H
#define ALGOEDGE_SPSC_QUEUE_H

#include <deque>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <stdexcept>

namespace AlgoEdge {

/**
 * @class SPSCQueue
 * @brief Thread-safe Single Producer Single Consumer queue
 * 
 * Lock-based queue implementation using mutex and condition variables
 * for synchronization between producer and consumer threads.
 * 
 * @tparam T The type of elements stored in the queue
 */
template<typename T>
class SPSCQueue {
public:
    /**
     * @brief Construct a new SPSCQueue
     * 
     * @param capacity Maximum number of elements in the queue
     */
    explicit SPSCQueue(size_t capacity)
        : capacity_(capacity),
          finished_(false) {
        if (capacity == 0) {
            throw std::invalid_argument("Queue capacity must be greater than 0");
        }
    }
    
    /**
     * @brief Push element (blocks if full)
     * 
     * @param item Item to push
     * @return true if pushed, false if queue finished
     */
    bool push(const T& item) {
        std::unique_lock<std::mutex> lock(mutex_);
        
        cvProducer_.wait(lock, [this] {
            return buffer_.size() < capacity_ || finished_.load();
        });
        
        if (finished_.load()) {
            return false;
        }
        
        buffer_.push_back(item);
        cvConsumer_.notify_one();
        return true;
    }
    
    /**
     * @brief Push element with move semantics (blocks if full)
     * 
     * @param item Item to push
     * @return true if pushed, false if queue finished
     */
    bool push(T&& item) {
        std::unique_lock<std::mutex> lock(mutex_);
        
        cvProducer_.wait(lock, [this] {
            return buffer_.size() < capacity_ || finished_.load();
        });
        
        if (finished_.load()) {
            return false;
        }
        
        buffer_.push_back(std::move(item));
        cvConsumer_.notify_one();
        return true;
    }
    
    /**
     * @brief Pop element (blocks if empty)
     * 
     * @param item Reference to store popped item
     * @return true if popped, false if queue finished and empty
     */
    bool pop(T& item) {
        std::unique_lock<std::mutex> lock(mutex_);
        
        cvConsumer_.wait(lock, [this] {
            return !buffer_.empty() || finished_.load();
        });
        
        if (buffer_.empty()) {
            return false;
        }
        
        item = std::move(buffer_.front());
        buffer_.pop_front();
        cvProducer_.notify_one();
        return true;
    }
    
    /**
     * @brief Signal end of production
     * 
     * Called by producer when done. Wakes waiting consumers.
     */
    void finish() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            finished_.store(true);
        }
        cvConsumer_.notify_all();
        cvProducer_.notify_all();
    }
    
    /**
     * @brief Check if queue is empty
     */
    bool isEmpty() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return buffer_.empty();
    }
    
    /**
     * @brief Check if queue is full
     */
    bool isFull() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return buffer_.size() >= capacity_;
    }
    
    /**
     * @brief Get current element count
     */
    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return buffer_.size();
    }
    
    /**
     * @brief Check if queue is marked finished
     */
    bool isFinished() const {
        return finished_.load();
    }
    
private:
    std::deque<T> buffer_;
    size_t capacity_;
    std::atomic<bool> finished_;
    
    mutable std::mutex mutex_;
    std::condition_variable cvProducer_;
    std::condition_variable cvConsumer_;
};

} // namespace AlgoEdge

#endif // ALGOEDGE_SPSC_QUEUE_H
