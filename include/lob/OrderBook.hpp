#pragma once

#include <cstddef>
#include <functional>
#include <list>
#include <map>
#include <optional>
#include <unordered_map>
#include <vector>

#include "lob/Order.hpp"
#include "lob/Trade.hpp"
#include "lob/Types.hpp"
#include "lob/OrderPool.hpp"

namespace lob
{

    class OrderBook
    {
    public:
        OrderBook() = default;

        OrderBook(const OrderBook &) = delete;
        OrderBook &operator=(const OrderBook &) = delete;

        void addOrder(Order order, std::vector<Trade> &trades);

        std::vector<Trade> addOrder(Order order);

        [[nodiscard]] bool cancelOrder(OrderId id);

        [[nodiscard]] std::optional<Price> bestBid() const noexcept;
        [[nodiscard]] std::optional<Price> bestAsk() const noexcept;
        [[nodiscard]] std::size_t orderCount() const noexcept;

    private:
        struct Level
        {
            OrderIndex head{kNoOrder};
            OrderIndex tail{kNoOrder};
        };
        using BidLevels = std::map<Price, Level, std::greater<Price>>;
        using AskLevels = std::map<Price, Level>;

        template <typename Levels>
        void matchAgainst(Levels &levels, Order &incoming, std::vector<Trade> &trades);

        void rest(const Order &order);

        template <typename Levels>
        void removeFromLevel(Levels &levels, OrderIndex index);

        void pushBack(Level &level, OrderIndex index);
        void unlink(Level &level, OrderIndex index);

        BidLevels bids_;
        AskLevels asks_;
        OrderPool pool_;

        std::unordered_map<OrderId, OrderIndex> orders_;
    };

}