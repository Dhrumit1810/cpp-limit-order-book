#include <gtest/gtest.h>
#include "lob/OrderPool.hpp"

namespace
{
    using lob::Order;
    using lob::OrderPool;
    using lob::Side;

    Order makeOrder(lob::OrderId id)
    {
        return Order{.id = id, .side = Side::Buy, .price = 100, .quantity = 10};
    }
    TEST(OrderPoolTest, AllocateStoresTheOrderInANewSlot)
    {
        OrderPool pool;

        const auto first = pool.allocate(makeOrder(1));
        const auto second = pool.allocate(makeOrder(2));

        EXPECT_NE(first, second);
        EXPECT_EQ(pool[first].order.id, 1u);
        EXPECT_EQ(pool[second].order.id, 2u);
        EXPECT_EQ(pool.size(), 2u);
    }

    TEST(OrderPoolTest, ReleasedSlotIsReused)
    {
        OrderPool pool;
        const auto first = pool.allocate(makeOrder(1));
        (void)pool.allocate(makeOrder(2));

        pool.release(first);
        const auto third = pool.allocate(makeOrder(3));
        EXPECT_EQ(third, first);
        EXPECT_EQ(pool[third].order.id, 3u);
        EXPECT_EQ(pool.size(), 2u);
    }

    TEST(OrderPoolTest, ReusedSlotIsNotLinkedToAnything)
    {
        OrderPool pool;
        const auto first = pool.allocate(makeOrder(1));
        pool[first].prev = 7;
        pool[first].next = 8;
        pool.release(first);

        const auto reused = pool.allocate(makeOrder(2));

        EXPECT_EQ(pool[reused].prev, lob::kNoOrder);
        EXPECT_EQ(pool[reused].next, lob::kNoOrder);
    }
    TEST(OrderPoolTest, IndicesStayValidWhenThePoolGrows)
    {
        OrderPool pool;
        const auto first = pool.allocate(makeOrder(1));

        for (lob::OrderId id = 2; id <= 1000; ++id)
        {
            (void)pool.allocate(makeOrder(id));
        }

        EXPECT_EQ(pool[first].order.id, 1u);
        EXPECT_EQ(pool.size(), 1000u);
    }
}