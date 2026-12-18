#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <thread>
#include <stdexcept>

#include "lob/SpscQueue.hpp"

namespace
{
    using lob::SpscQueue;
    TEST(SpscQueueTest, PopsItemsInTheOrderTheyWerePushed)
    {
        SpscQueue<int> queue(4);
        EXPECT_TRUE(queue.tryPush(1));
        EXPECT_TRUE(queue.tryPush(2));
        EXPECT_TRUE(queue.tryPush(3));

        EXPECT_EQ(queue.tryPop(), 1);
        EXPECT_EQ(queue.tryPop(), 2);
        EXPECT_EQ(queue.tryPop(), 3);
    }

    TEST(SpscQueueTest, PopFromAnEmptyQueueReturnsNothing)
    {
        SpscQueue<int> queue(4);
        EXPECT_EQ(queue.tryPop(), std::nullopt);
    }

    TEST(SpscQueueTest, PushToAFullQueueFailsUntilSomethingIsPopped)
    {
        SpscQueue<int> queue(4);
        for (int i = 0; i < 4; ++i)
        {
            EXPECT_TRUE(queue.tryPush(i));
        }
        EXPECT_FALSE(queue.tryPush(4));

        EXPECT_EQ(queue.tryPop(), 0);
        EXPECT_TRUE(queue.tryPush(4));
    }

    TEST(SpscQueueTest, ReusesSlotsAsTheCountersGoRoundTheRing)
    {
        SpscQueue<int> queue(4);
        for (int i = 0; i < 10; ++i)
        {
            EXPECT_TRUE(queue.tryPush(i));
            EXPECT_EQ(queue.tryPop(), i);
        }
        EXPECT_EQ(queue.tryPop(), std::nullopt);
    }

    TEST(SpscQueueTest, RejectsACapacityThatIsNotAPowerOfTwo)
    {
        EXPECT_THROW(SpscQueue<int>(0), std::invalid_argument);
        EXPECT_THROW(SpscQueue<int>(3), std::invalid_argument);
        EXPECT_NO_THROW(SpscQueue<int>(8));
    }

    TEST(SpscQueueTest, OneProducerAndOneConsumerPassEveryItemInOrder)
    {
        constexpr std::int64_t kItems = 200'000;
        SpscQueue<std::int64_t> queue(64);

        std::thread producer([&queue]
                             {
            for (std::int64_t i = 0; i < kItems; ++i)
            {
                while (!queue.tryPush(i))
                {
                    std::this_thread::yield();   
                }
            } });

        std::int64_t expected = 0;
        std::size_t outOfOrder = 0;
        while (expected < kItems)
        {
            if (const auto item = queue.tryPop())
            {
                if (*item != expected)
                {
                    ++outOfOrder;
                }
                ++expected;
            }
            else
            {
                std::this_thread::yield();
            }
        }
        producer.join();

        EXPECT_EQ(outOfOrder, 0u);
        EXPECT_EQ(queue.tryPop(), std::nullopt);
    }
}