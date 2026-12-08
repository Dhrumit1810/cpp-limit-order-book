#include <gtest/gtest.h>

#include <ostream>
#include <stdexcept>
#include <vector>

#include "lob/Order.hpp"
#include "lob/OrderBook.hpp"
#include "lob/Trade.hpp"

namespace lob
{

    void PrintTo(const Trade &trade, std::ostream *os)
    {
        *os << "Trade{resting #" << trade.restingOrderId << ", incoming #" << trade.incomingOrderId
            << ", " << trade.quantity << " @ " << trade.price << "}";
    }

}

namespace
{

    using lob::OrderBook;
    using lob::Trade;

    lob::Order buy(lob::OrderId id, lob::Price price, lob::Quantity quantity)
    {
        return {.id = id, .side = lob::Side::Buy, .price = price, .quantity = quantity};
    }

    lob::Order sell(lob::OrderId id, lob::Price price, lob::Quantity quantity)
    {
        return {.id = id, .side = lob::Side::Sell, .price = price, .quantity = quantity};
    }

    TEST(OrderBookTest, OrdersThatDoNotCrossBothRest)
    {
        OrderBook book;

        EXPECT_TRUE(book.addOrder(buy(1, 100, 10)).empty());
        EXPECT_TRUE(book.addOrder(sell(2, 101, 10)).empty());

        EXPECT_EQ(book.bestBid(), 100);
        EXPECT_EQ(book.bestAsk(), 101);
        EXPECT_EQ(book.orderCount(), 2u);
    }

    TEST(OrderBookTest, BuyAtExactlyTheAskPriceTrades)
    {
        OrderBook book;
        book.addOrder(sell(1, 101, 10));

        const auto trades = book.addOrder(buy(2, 101, 10));

        ASSERT_EQ(trades.size(), 1u);
        EXPECT_EQ(trades[0], (Trade{.restingOrderId = 1, .incomingOrderId = 2, .price = 101, .quantity = 10}));
        EXPECT_EQ(book.orderCount(), 0u);
    }

    TEST(OrderBookTest, SellAtExactlyTheBidPriceTrades)
    {
        OrderBook book;
        book.addOrder(buy(1, 100, 10));

        const auto trades = book.addOrder(sell(2, 100, 10));

        ASSERT_EQ(trades.size(), 1u);
        EXPECT_EQ(trades[0], (Trade{.restingOrderId = 1, .incomingOrderId = 2, .price = 100, .quantity = 10}));
    }

    TEST(OrderBookTest, BetterPriceFillsFirst)
    {
        OrderBook book;
        book.addOrder(sell(1, 102, 10));
        book.addOrder(sell(2, 101, 10));

        const auto trades = book.addOrder(buy(3, 102, 10));

        ASSERT_EQ(trades.size(), 1u);
        EXPECT_EQ(trades[0].restingOrderId, 2u);
    }

    TEST(OrderBookTest, EarlierOrderFillsFirstAtTheSamePrice)
    {
        OrderBook book;
        book.addOrder(sell(1, 101, 10));
        book.addOrder(sell(2, 101, 10));

        const auto trades = book.addOrder(buy(3, 101, 10));

        ASSERT_EQ(trades.size(), 1u);
        EXPECT_EQ(trades[0].restingOrderId, 1u);
    }

    TEST(OrderBookTest, TradeHappensAtTheRestingPrice)
    {
        OrderBook book;
        book.addOrder(sell(1, 101, 10));

        const auto trades = book.addOrder(buy(2, 105, 10));

        ASSERT_EQ(trades.size(), 1u);
        EXPECT_EQ(trades[0].price, 101);
    }

    TEST(OrderBookTest, MatchingStopsAtTheLimitPriceAndTheRemainderRests)
    {
        OrderBook book;
        book.addOrder(sell(1, 101, 10));
        book.addOrder(sell(2, 102, 10));
        book.addOrder(sell(3, 104, 10));

        const auto trades = book.addOrder(buy(4, 102, 30));

        ASSERT_EQ(trades.size(), 2u);
        EXPECT_EQ(trades[0].price, 101);
        EXPECT_EQ(trades[1].price, 102);
        EXPECT_EQ(book.bestBid(), 102);
        EXPECT_EQ(book.bestAsk(), 104);
    }

    TEST(OrderBookTest, PartiallyFilledIncomingOrderRestsWithItsRemainder)
    {
        OrderBook book;
        book.addOrder(sell(1, 101, 30));
        book.addOrder(buy(2, 101, 100));

        const auto trades = book.addOrder(sell(3, 101, 100));

        ASSERT_EQ(trades.size(), 1u);
        EXPECT_EQ(trades[0], (Trade{.restingOrderId = 2, .incomingOrderId = 3, .price = 101, .quantity = 70}));
    }

    TEST(OrderBookTest, PartiallyFilledRestingOrderKeepsItsPlaceInLine)
    {
        OrderBook book;
        book.addOrder(sell(1, 101, 50));
        book.addOrder(sell(2, 101, 50));
        book.addOrder(buy(3, 101, 20));

        const auto trades = book.addOrder(buy(4, 101, 40));

        ASSERT_EQ(trades.size(), 2u);
        EXPECT_EQ(trades[0], (Trade{.restingOrderId = 1, .incomingOrderId = 4, .price = 101, .quantity = 30}));
        EXPECT_EQ(trades[1], (Trade{.restingOrderId = 2, .incomingOrderId = 4, .price = 101, .quantity = 10}));
    }

    TEST(OrderBookTest, CancelRemovesTheRestingOrder)
    {
        OrderBook book;
        book.addOrder(buy(1, 100, 10));

        EXPECT_TRUE(book.cancelOrder(1));

        EXPECT_EQ(book.orderCount(), 0u);
        EXPECT_FALSE(book.bestBid().has_value());
    }

    TEST(OrderBookTest, CancelledOrderNoLongerTrades)
    {
        OrderBook book;
        book.addOrder(sell(1, 101, 10));
        book.addOrder(sell(2, 101, 10));
        ASSERT_TRUE(book.cancelOrder(1));

        const auto trades = book.addOrder(buy(3, 101, 10));

        ASSERT_EQ(trades.size(), 1u);
        EXPECT_EQ(trades[0].restingOrderId, 2u);
    }

    TEST(OrderBookTest, CancelReturnsFalseForUnknownOrAlreadyCancelledOrders)
    {
        OrderBook book;
        book.addOrder(buy(1, 100, 10));

        EXPECT_FALSE(book.cancelOrder(42));
        EXPECT_TRUE(book.cancelOrder(1));
        EXPECT_FALSE(book.cancelOrder(1));
    }

    TEST(OrderBookTest, FullyFilledOrderCannotBeCancelled)
    {
        OrderBook book;
        book.addOrder(sell(1, 101, 10));
        book.addOrder(buy(2, 101, 10));
        EXPECT_FALSE(book.cancelOrder(1));
    }

    TEST(OrderBookTest, RejectsNonPositiveQuantity)
    {
        OrderBook book;

        EXPECT_THROW(book.addOrder(buy(1, 100, 0)), std::invalid_argument);
        EXPECT_THROW(book.addOrder(buy(2, 100, -5)), std::invalid_argument);
        EXPECT_EQ(book.orderCount(), 0u);
    }

    TEST(OrderBookTest, RejectsDuplicateRestingOrderId)
    {
        OrderBook book;
        book.addOrder(buy(1, 100, 10));

        EXPECT_THROW(book.addOrder(sell(1, 200, 10)), std::invalid_argument);
        EXPECT_EQ(book.orderCount(), 1u);
    }

    TEST(OrderBookTest, DryRunScenario)
    {
        OrderBook book;
        EXPECT_TRUE(book.addOrder(sell(1, 102, 50)).empty()); // Asha
        EXPECT_TRUE(book.addOrder(sell(2, 104, 40)).empty()); // Farhan
        EXPECT_TRUE(book.addOrder(buy(3, 100, 30)).empty());  // Bharat
        EXPECT_TRUE(book.addOrder(sell(4, 101, 20)).empty()); // Chetan
        EXPECT_EQ(book.bestBid(), 100);
        EXPECT_EQ(book.bestAsk(), 101);

        // Divya crosses the spread
        EXPECT_EQ(book.addOrder(buy(5, 101, 20)),
                  (std::vector<Trade>{{.restingOrderId = 4, .incomingOrderId = 5, .price = 101, .quantity = 20}}));

        // Esha is partially filled; her remaining 20 rest as the best bid
        EXPECT_EQ(book.addOrder(buy(6, 102, 70)),
                  (std::vector<Trade>{{.restingOrderId = 1, .incomingOrderId = 6, .price = 102, .quantity = 50}}));
        EXPECT_EQ(book.bestBid(), 102);
        EXPECT_EQ(book.bestAsk(), 104);

        // Girish sells to the two best bids
        EXPECT_EQ(book.addOrder(sell(7, 100, 40)),
                  (std::vector<Trade>{
                      {.restingOrderId = 6, .incomingOrderId = 7, .price = 102, .quantity = 20},
                      {.restingOrderId = 3, .incomingOrderId = 7, .price = 100, .quantity = 20},
                  }));
        EXPECT_EQ(book.bestBid(), 100);
        EXPECT_EQ(book.bestAsk(), 104);
        EXPECT_EQ(book.orderCount(), 2u);
    }
}
