#pragma once

#include <atomic>
#include <optional>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace lob
{
    inline constexpr std::size_t kCacheLineSize = 128;
    template <typename T>
    class SpscQueue
    {
    public:
        explicit SpscQueue(std::size_t capacity)
            : slots_(capacity), mask_(capacity - 1)
        {
            if (capacity == 0 || (capacity & (capacity - 1)) != 0)
            {
                throw std::invalid_argument("SpscQueue capacity must be a power of two");
            }
        }

        [[nodiscard]] bool tryPush(T item)
        {
            const std::size_t tail = tail_.load(std::memory_order_relaxed);
            const std::size_t head = head_.load(std::memory_order_acquire);

            if ((tail - head) == slots_.size())
            {
                return false;
            }
            slots_[tail & mask_] = std::move(item);
            tail_.store(tail + 1, std::memory_order_release);
            return true;
        }

        [[nodiscard]] std::optional<T> tryPop()
        {
            const std::size_t head = head_.load(std::memory_order_relaxed);
            const std::size_t tail = tail_.load(std::memory_order_acquire);
            if (head == tail)
            {
                return std::nullopt;
            }
            T item = std::move(slots_[head & mask_]);
            head_.store(head + 1, std::memory_order_release);
            return item;
        }

    private:
        std::vector<T> slots_;
        std::size_t mask_;
        alignas(kCacheLineSize) std::atomic<std::size_t> head_{0};
        alignas(kCacheLineSize) std::atomic<std::size_t> tail_{0};
    };
}