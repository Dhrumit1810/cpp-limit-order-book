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

            Level &level = levelIt->second;
            while (incoming.quantity > 0 && level.head != kNoOrder)
            {
                const OrderIndex index = level.head;
                Order &resting = pool_[index].order;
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
                    unlink(level, index);
                    pool_.release(index);
                }
            }

            if (level.head == kNoOrder)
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
        std::vector<Trade> trades;
        addOrder(order, trades);
        return trades;
    }

    void OrderBook::rest(const Order &order)
    {
        const OrderIndex index = pool_.allocate(order);

        Level &level = (order.side == Side::Buy) ? bids_[order.price] : asks_[order.price];
        pushBack(level, index);
        orders_.emplace(order.id, index);
    }

    void OrderBook::pushBack(Level &level, OrderIndex index)
    {
        pool_[index].prev = level.tail;
        if (level.tail == kNoOrder)
        {
            level.head = index;
        }
        else
        {
            pool_[level.tail].next = index;
        }
        level.tail = index;
    }

    void OrderBook::unlink(Level &level, OrderIndex index)
    {
        const OrderIndex prev = pool_[index].prev;
        const OrderIndex next = pool_[index].next;

        if (prev == kNoOrder)
        {
            level.head = next;
        }
        else
        {
            pool_[prev].next = next;
        }

        if (next == kNoOrder)
        {
            level.tail = prev;
        }
        else
        {
            pool_[next].prev = prev;
        }
    }
    template <typename Levels>
    void OrderBook::removeFromLevel(Levels &levels, OrderIndex index)
    {
        const auto levelIt = levels.find(pool_[index].order.price);
        unlink(levelIt->second, index);
        if (levelIt->second.head == kNoOrder)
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
        const OrderIndex index = found->second;
        if (pool_[index].order.side == Side::Buy)
        {
            removeFromLevel(bids_, index);
        }
        else
        {
            removeFromLevel(asks_, index);
        }
        orders_.erase(found);
        pool_.release(index);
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