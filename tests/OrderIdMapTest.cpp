#include <gtest/gtest.h>

#include <random>
#include <unordered_map>

#include "lob/OrderIdMap.hpp"

namespace
{
    using lob::kNoOrder;
    using lob::OrderIdMap;

    TEST(OrderIdMapTest, FindsWhatWasInserted)
    {
        OrderIdMap map;
        map.insert(7, 70);
        map.insert(8, 80);

        EXPECT_EQ(map.find(7), 70u);
        EXPECT_EQ(map.find(8), 80u);
        EXPECT_EQ(map.find(9), kNoOrder);
        EXPECT_TRUE(map.contains(7));
        EXPECT_FALSE(map.contains(9));
        EXPECT_EQ(map.size(), 2u);
    }

    TEST(OrderIdMapTest, EraseRemovesOnlyThatId)
    {
        OrderIdMap map;
        map.insert(7, 70);
        map.insert(8, 80);

        EXPECT_TRUE(map.erase(7));
        EXPECT_FALSE(map.erase(7));
        EXPECT_EQ(map.find(7), kNoOrder);
        EXPECT_EQ(map.find(8), 80u);
        EXPECT_EQ(map.size(), 1u);
    }

    TEST(OrderIdMapTest, EmptyMapFindsNothing)
    {
        OrderIdMap map;

        EXPECT_EQ(map.find(1), kNoOrder);
        EXPECT_FALSE(map.erase(1));
        EXPECT_EQ(map.size(), 0u);
    }

    TEST(OrderIdMapTest, KeepsEverythingWhenItGrows)
    {
        OrderIdMap map;
        for (lob::OrderId id = 1; id <= 1000; ++id)
        {
            map.insert(id, static_cast<lob::OrderIndex>(id * 10));
        }

        for (lob::OrderId id = 1; id <= 1000; ++id)
        {
            ASSERT_EQ(map.find(id), id * 10);
        }
        EXPECT_EQ(map.size(), 1000u);
    }

    TEST(OrderIdMapTest, BehavesLikeStdUnorderedMap)
    {
        OrderIdMap map;
        std::unordered_map<lob::OrderId, lob::OrderIndex> expected;
        std::mt19937_64 rng(42);

        for (int step = 0; step < 200'000; ++step)
        {
            const lob::OrderId id = rng() % 2'000;
            const auto action = rng() % 3;
            if (action == 0 && !expected.contains(id))
            {
                const auto slot = static_cast<lob::OrderIndex>(rng() % 1'000'000);
                map.insert(id, slot);
                expected.emplace(id, slot);
            }
            else if (action == 1)
            {
                ASSERT_EQ(map.erase(id), expected.erase(id) == 1);
            }
            else
            {
                const auto found = expected.find(id);
                ASSERT_EQ(map.find(id), found == expected.end() ? kNoOrder : found->second);
            }
            ASSERT_EQ(map.size(), expected.size());
        }
    }

}