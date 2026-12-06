#include <iostream>

#include "lob/Order.hpp"
#include "lob/OrderBook.hpp"

int main()
{
    lob::OrderBook book;
    std::cout << "Order book is created . Orders resting: " << book.orderCount() << '\n';

    const lob::Order order{
        .id = 1,
        .side = lob::Side::Buy,
        .price = 10167,
        .quantity = 100,
    };
    std::cout << "Order #" << order.id
              << " | " << lob::toString(order.side)
              << " | price (ticks): " << order.price
              << " | qty: " << order.quantity << '\n';
    std::cout << "sizeof(Order) = " << sizeof(lob::Order) << " bytes\n";
    return 0;
}