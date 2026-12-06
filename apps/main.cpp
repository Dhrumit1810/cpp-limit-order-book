#include <iostream>

#include "lob/OrderBook.hpp"

int main()
{
    lob::OrderBook book;
    std::cout << "Order book created. Orders resting: " << book.orderCount() << '\n';
    return 0;
}