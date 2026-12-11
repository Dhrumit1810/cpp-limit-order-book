#include "lob/OrderBook.hpp"

#include <algorithm>
#include <iterator>
#include <stdexcept>

namespace lob
{

    namespace
    {

        [[nodiscard]] bool crosses(const Order &incoming, Price restingPrice) noexcept
        {
            return incoming.side == Side::Buy ? incoming.price >= restingPrice
                                              : incoming.price <= restingPrice;
        }

    } // namespace

    template <typename Levels>
    void OrderBook::matchAgainst(Levels &levels, Order &incoming, std::vector<Trade> &trades)
    {

        while (incoming.quantity > 0 && !levels.empty())
        {
            const auto levelIt = levels.begin();
            const Price levelPrice = levelIt->first;
            if (!crosses(incoming, levelPrice))
            {
                break;
            }

            OrderQueue &queue = levelIt->second;
            while (incoming.quantity > 0 && !queue.empty())
            {
                Order &resting = queue.front();
                const Quantity fill = std::min(incoming.quantity, resting.quantity);

                trades.push_back(Trade{
                    .restingOrderId = resting.id,
                    .incomingOrderId = incoming.id,
                    .price = levelPrice,
                    .quantity = fill,
                });

                incoming.quantity -= fill;
                resting.quantity -= fill;

                if (resting.quantity == 0)
                {
                    orders_.erase(resting.id);
                    queue.pop_front();
                }
            }

            if (queue.empty())
            {
                levels.erase(levelIt);
            }
        }
    }

    void OrderBook::addOrder(Order order, std::vector<Trade> &trades)
    {
        trades.clear();
        if (order.quantity <= 0)
        {
            throw std::invalid_argument("order quantity must be positive");
        }
        if (orders_.contains(order.id))
        {
            throw std::invalid_argument("an order with this id is already resting");
        }

        if (order.side == Side::Buy)
        {
            matchAgainst(asks_, order, trades);
        }
        else
        {
            matchAgainst(bids_, order, trades);
        }

        if (order.quantity > 0)
        {
            rest(order);
        }
    }

    std::vector<Trade> OrderBook::addOrder(Order order)
    {
        if (order.quantity <= 0)
        {
            throw std::invalid_argument("order quantity must be positive");
        }
        if (orders_.contains(order.id))
        {
            throw std::invalid_argument("an order with this id is already resting");
        }

        std::vector<Trade> trades;
        if (order.side == Side::Buy)
        {
            matchAgainst(asks_, order, trades);
        }
        else
        {
            matchAgainst(bids_, order, trades);
        }

        if (order.quantity > 0)
        {
            rest(order);
        }
        return trades;
    }

    void OrderBook::rest(const Order &order)
    {

        OrderQueue &queue = (order.side == Side::Buy) ? bids_[order.price] : asks_[order.price];
        queue.push_back(order);
        orders_.emplace(order.id, std::prev(queue.end()));
    }
    template <typename Levels>
    void OrderBook::removeFromLevel(Levels &levels, OrderQueue::iterator orderIt)
    {
        const auto levelIt = levels.find(orderIt->price);
        levelIt->second.erase(orderIt);
        if (levelIt->second.empty())
        {
            levels.erase(levelIt);
        }
    }

    bool OrderBook::cancelOrder(OrderId id)
    {
        const auto found = orders_.find(id);
        if (found == orders_.end())
        {
            return false;
        }

        const OrderQueue::iterator orderIt = found->second;
        if (orderIt->side == Side::Buy)
        {
            removeFromLevel(bids_, orderIt);
        }
        else
        {
            removeFromLevel(asks_, orderIt);
        }

        orders_.erase(found);
        return true;
    }
    std::optional<Price> OrderBook::bestBid() const noexcept
    {
        if (bids_.empty())
        {
            return std::nullopt;
        }
        return bids_.begin()->first;
    }

    std::optional<Price> OrderBook::bestAsk() const noexcept
    {
        if (asks_.empty())
        {
            return std::nullopt;
        }
        return asks_.begin()->first;
    }

    std::size_t OrderBook::orderCount() const noexcept
    {
        return orders_.size();
    }

}