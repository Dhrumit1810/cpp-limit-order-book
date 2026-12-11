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

namespace lob
{

    class OrderBook
    {
    public:
        OrderBook() = default;

        OrderBook(const OrderBook &) = delete;
        OrderBook &operator=(const OrderBook &) = delete;

        void addOrder(Order order,std::vector<Trade> &trades);

        std::vector<Trade> addOrder(Order order);

        [[nodiscard]] bool cancelOrder(OrderId id);

        [[nodiscard]] std::optional<Price> bestBid() const noexcept;
        [[nodiscard]] std::optional<Price> bestAsk() const noexcept;
        [[nodiscard]] std::size_t orderCount() const noexcept;

    private:
        using OrderQueue = std::list<Order>;

        using BidLevels = std::map<Price, OrderQueue, std::greater<Price>>;
        using AskLevels = std::map<Price, OrderQueue>;

        template <typename Levels>
        void matchAgainst(Levels &levels, Order &incoming, std::vector<Trade> &trades);

        void rest(const Order &order);

        template <typename Levels>
        void removeFromLevel(Levels &levels, OrderQueue::iterator orderIt);



        BidLevels bids_;
        AskLevels asks_;

        std::unordered_map<OrderId, OrderQueue::iterator> orders_;
    };

}