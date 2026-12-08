#pragma once

#include "lob/Types.hpp"

namespace lob
{

    struct Trade
    {
        OrderId restingOrderId{0};
        OrderId incomingOrderId{0};
        Price price{0};
        Quantity quantity{0};

        bool operator==(const Trade &) const = default;
    };

}