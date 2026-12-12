#pragma once

#include <cstddef>
#include <cstdint>
#include <climits>
#include <stdexcept>
#include <vector>

#include "lob/Order.hpp"

namespace lob
{
    using OrderIndex = std::uint32_t;
    inline constexpr OrderIndex kNoOrder = std::numeric_limits<OrderIndex>::max();

    struct OrderNode
    {
        Order order;
        OrderIndex prev{kNoOrder};
        OrderIndex next{kNoOrder};
    };
    class OrderPool
    {
    public:
        [[nodiscard]] OrderIndex allocate(const Order &order)
        {
            if (!freeSlots_.empty())
            {
                const OrderIndex index = freeSlots_.back();
                freeSlots_.pop_back();
                nodes_[index] = OrderNode{order, kNoOrder, kNoOrder};
                return index;
            }
            if (nodes_.size() >= kNoOrder)
            {
                throw std::length_error("order pool is full ");
            }
            nodes_.push_back(OrderNode{order, kNoOrder, kNoOrder});
            return static_cast<OrderIndex>(nodes_.size() - 1);
        }

        void release(OrderIndex index)
        {
            freeSlots_.push_back(index);
        }

        OrderNode &operator[](OrderIndex index) noexcept
        {
            return nodes_[index];
        }

        const OrderNode &operator[](OrderIndex index) const noexcept
        {
            return nodes_[index];
        }

        [[nodiscard]] std::size_t size() const noexcept
        {
            return nodes_.size() - freeSlots_.size();
        }

    private:
        std::vector<OrderNode> nodes_;
        std::vector<OrderIndex> freeSlots_;
    };
}