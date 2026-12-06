#pragma once

#include "lob/Types.hpp"

namespace lob
{
    struct Order
    {
        OrderId id{0};
        Side side{Side::Buy};
        Price price{0};
        Quantity quantity{0};
    };
}