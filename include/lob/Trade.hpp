#pragma once

#include "lob/Types.hpp"

namespace lob
{
    struct Trade
    {
        OrderId restingOrderId{0};
        OrderId incomingOrderId{0};
        Price price{0}; // always the resting order's price 
        Quantity quantity{0};
    };
}