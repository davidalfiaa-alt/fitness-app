#pragma once

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <optional>

// Bounded thread-safe queue that drops the OLDEST item when full.
// In real-time video a stale frame is worse than a skipped one: this keeps latency bounded
// when a downstream stage (inference) is slower than the upstream one (camera).
template <typename T>
class DropOldestQueue {
public:
    explicit DropOldestQueue(std::size_t capacity) : cap_(capacity) {}

    void push(T item) {
        {
            std::lock_guard lk(m_);
            if (closed_) return;
            if (q_.size() == cap_) {
                q_.pop_front();
                ++dropped_;
            }
            q_.push_back(std::move(item));
        }
        cv_.notify_one();
    }

    // Blocks until an item is available. Returns nullopt once closed and drained.
    std::optional<T> pop() {
        std::unique_lock lk(m_);
        cv_.wait(lk, [&] { return closed_ || !q_.empty(); });
        if (q_.empty()) return std::nullopt;
        T item = std::move(q_.front());
        q_.pop_front();
        return item;
    }

    void close() {
        {
            std::lock_guard lk(m_);
            closed_ = true;
        }
        cv_.notify_all();
    }

    std::size_t dropped() const {
        std::lock_guard lk(m_);
        return dropped_;
    }

private:
    mutable std::mutex m_;
    std::condition_variable cv_;
    std::deque<T> q_;
    std::size_t cap_;
    std::size_t dropped_ = 0;
    bool closed_ = false;
};
