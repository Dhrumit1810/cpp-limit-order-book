#pragma once

#include <variant>

#include "lob/Order.hpp"
#include "lob/Trade.hpp"
#include "lob/Types.hpp"

namespace lob
{
    struct NewOrder
    {
        Order order;
    };

    struct CancelOrder
    {
        OrderId id{0};
    };

    using Command = std::variant<NewOrder, CancelOrder>;

    struct OrderRejected
    {
        OrderId id{0};
        bool operator==(const OrderRejected &) const = default;
    };

    struct OrderCancelled
    {
        OrderId id{0};
        bool operator==(const OrderCancelled &) const = default;
    };
    struct CancelRejected
    {
        OrderId id{0};
        bool operator==(const CancelRejected &) const = default;
    };

    using Event = std::variant<Trade, OrderRejected, OrderCancelled, CancelRejected>;
}