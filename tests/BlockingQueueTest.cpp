#include <gtest/gtest.h>

#include <chrono>
#include <optional>
#include <thread>

#include "lob/BlockingQueue.hpp"

namespace
{
    using lob::BlockingQueue;

    TEST(BlockingQueueTest, PopsItemsInTheOrderTheyWerePushed)
    {
        BlockingQueue<int> queue;
        EXPECT_TRUE(queue.push(1));
        EXPECT_TRUE(queue.push(2));
        EXPECT_TRUE(queue.push(3));

        EXPECT_EQ(queue.pop(), 1);
        EXPECT_EQ(queue.pop(), 2);
        EXPECT_EQ(queue.pop(), 3);
    }

    TEST(BlockingQueueTest, ClosedQueueStillHandsOutWhatIsLeft)
    {
        BlockingQueue<int> queue;
        EXPECT_TRUE(queue.push(1));
        EXPECT_TRUE(queue.push(2));
        queue.close();

        EXPECT_EQ(queue.pop(), 1);
        EXPECT_EQ(queue.pop(), 2);
        EXPECT_EQ(queue.pop(), std::nullopt);
    }

    TEST(BlockingQueueTest, PushAfterCloseIsRejected)
    {
        BlockingQueue<int> queue;
        queue.close();

        EXPECT_FALSE(queue.push(1));
        EXPECT_EQ(queue.pop(), std::nullopt);
    }

    TEST(BlockingQueueTest, PopWaitsUntilSomethingIsPushed)
    {
        BlockingQueue<int> queue;
        std::optional<int> received;

        std::thread consumer([&]
                             { received = queue.pop(); });
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        EXPECT_TRUE(queue.push(42));
        consumer.join();

        EXPECT_EQ(received, 42);
    }

    TEST(BlockingQueueTest, CloseWakesUpAWaitingPop)
    {
        BlockingQueue<int> queue;
        std::optional<int> received = -1;

        std::thread consumer([&]
                             { received = queue.pop(); });
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        queue.close();
        consumer.join();

        EXPECT_EQ(received, std::nullopt);
    }

}