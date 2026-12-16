#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <thread>
#include <vector>
#include <variant>

#include "lob/MatchingEngine.hpp"
#include "lob/Messages.hpp"

namespace
{
    using lob::Event;
    using lob::MatchingEngine;
    using lob::Order;
    using lob::Side;

    std::vector<Event> stopAndCollect(MatchingEngine &engine)
    {
        engine.stop();
        std::vector<Event> events;

        while (auto event = engine.nextEvent())
        {
            events.push_back(*event);
        }
        return events;
    }

    TEST(MatchingEngineTest, ReportsTradesAsEvents)
    {
        MatchingEngine engine;
        EXPECT_TRUE(engine.submit(Order{.id = 1, .side = Side::Sell, .price = 100, .quantity = 5}));
        EXPECT_TRUE(engine.submit(Order{.id = 2, .side = Side::Buy, .price = 100, .quantity = 5}));

        const std::vector<Event> expected{
            lob::Trade{.restingOrderId = 1, .incomingOrderId = 2, .price = 100, .quantity = 5},
        };
        EXPECT_EQ(stopAndCollect(engine), expected);
    }

    TEST(MatchingEngineTest, RejectsABadOrderAndKeepsRunning)
    {
        MatchingEngine engine;
        EXPECT_TRUE(engine.submit(Order{.id = 1, .side = Side::Buy, .price = 100, .quantity = 0}));
        EXPECT_TRUE(engine.submit(Order{.id = 2, .side = Side::Sell, .price = 100, .quantity = 3}));
        EXPECT_TRUE(engine.submit(Order{.id = 3, .side = Side::Buy, .price = 100, .quantity = 3}));

        const std::vector<Event> expected{
            lob::OrderRejected{.id = 1},
            lob::Trade{.restingOrderId = 2, .incomingOrderId = 3, .price = 100, .quantity = 3},
        };
        EXPECT_EQ(stopAndCollect(engine), expected);
    }

    TEST(MatchingEngineTest, ReportsWhetherACancelWorked)
    {
        MatchingEngine engine;
        EXPECT_TRUE(engine.submit(Order{.id = 1, .side = Side::Buy, .price = 100, .quantity = 5}));
        EXPECT_TRUE(engine.cancel(1));
        EXPECT_TRUE(engine.cancel(1));

        const std::vector<Event> expected{
            lob::OrderCancelled{.id = 1},
            lob::CancelRejected{.id = 1},
        };
        EXPECT_EQ(stopAndCollect(engine), expected);
    }

    TEST(MatchingEngineTest, RefusesCommandsAfterStop)
    {
        MatchingEngine engine;
        engine.stop();

        EXPECT_FALSE(engine.submit(Order{.id = 1, .side = Side::Buy, .price = 100, .quantity = 5}));
        EXPECT_FALSE(engine.cancel(1));
        EXPECT_EQ(engine.nextEvent(), std::nullopt);
    }

    TEST(MatchingEngineTest, HandlesOrdersFromManyThreads)
    {
        constexpr lob::OrderId kOrdersPerTrader = 10'000;
        MatchingEngine engine;

        auto trader = [&engine](lob::OrderId firstId, Side side)
        {
            for (lob::OrderId i = 0; i < kOrdersPerTrader; ++i)
            {
                EXPECT_TRUE(engine.submit(Order{.id = firstId + i, .side = side, .price = 100, .quantity = 1}));
            }
        };
        std::thread buyer(trader, 1, Side::Buy);
        std::thread seller(trader, 1'000'000, Side::Sell);
        buyer.join();
        seller.join();

        std::size_t trades = 0;
        for (const Event &event : stopAndCollect(engine))
        {
            EXPECT_TRUE(std::holds_alternative<lob::Trade>(event));
            if (std::holds_alternative<lob::Trade>(event))
            {
                ++trades;
            }
        }
        EXPECT_EQ(trades, kOrdersPerTrader);
    }

}
