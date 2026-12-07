#include <iostream>
#include <optional>
#include <string>
#include <vector>

#include "lob/Order.hpp"
#include "lob/OrderBook.hpp"
#include "lob/Trade.hpp"

namespace
{

    void printTrades(const std::vector<lob::Trade> &trades)
    {
        if (trades.empty())
        {
            std::cout << "  (no trades)\n";
        }
        for (const lob::Trade &trade : trades)
        {
            std::cout << "  TRADE " << trade.quantity << " @ " << trade.price
                      << "  (resting #" << trade.restingOrderId
                      << ", incoming #" << trade.incomingOrderId << ")\n";
        }
    }

    std::string priceOrDash(std::optional<lob::Price> price)
    {
        return price ? std::to_string(*price) : "-";
    }

    void printTopOfBook(const lob::OrderBook &book)
    {
        std::cout << "  best bid: " << priceOrDash(book.bestBid())
                  << " | best ask: " << priceOrDash(book.bestAsk())
                  << " | resting orders: " << book.orderCount() << '\n';
    }

} // namespace

int main()
{
    lob::OrderBook book;

    std::cout << "Add three sell orders:\n";
    book.addOrder({.id = 1, .side = lob::Side::Sell, .price = 101, .quantity = 50});
    book.addOrder({.id = 2, .side = lob::Side::Sell, .price = 101, .quantity = 30});
    book.addOrder({.id = 3, .side = lob::Side::Sell, .price = 102, .quantity = 40});
    printTopOfBook(book);

    std::cout << "\nBuy 100 @ 102 (crosses the spread):\n";
    printTrades(book.addOrder({.id = 4, .side = lob::Side::Buy, .price = 102, .quantity = 100}));
    printTopOfBook(book);

    std::cout << "\nBuy 50 @ 103 (partial fill, remainder rests):\n";
    printTrades(book.addOrder({.id = 5, .side = lob::Side::Buy, .price = 103, .quantity = 50}));
    printTopOfBook(book);

    return 0;
}