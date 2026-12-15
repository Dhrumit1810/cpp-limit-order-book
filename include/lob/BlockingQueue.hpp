#pragma once

#include <condition_variable>
#include <mutex>
#include <optional>
#include <utility>
#include <deque>

namespace lob
{
    template <typename T>
    class BlockingQueue
    {
    public:
        [[nodiscard]] bool push(T item)
        {
            {
                std::scoped_lock lock(mutex_);
                if (closed_)
                {
                    return false;
                }
                items_.push_back(std::move(item));
            }
            notEmpty_.notify_one();
            return true;
        }

        [[nodiscard]] std::optional<T> pop()
        {
            std::unique_lock lock(mutex_);
            notEmpty_.wait(lock, [this]
                           { return !items_.empty() || closed_; });
            if (items_.empty())
            {
                return std::nullopt;
            }
            T item = std::move(items_.front());
            items_.pop_front();
            return item;
        }

        void close()
        {
            {
                std::scoped_lock lock(mutex_);
                closed_ = true;
            }
            notEmpty_.notify_all();
        }

    private:
        std::mutex mutex_;
        std::condition_variable notEmpty_;
        std::deque<T> items_;
        bool closed_{false};
    };
}