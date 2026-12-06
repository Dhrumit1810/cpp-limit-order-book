#pragma once

#include <cstdint>
#include <string_view>

namespace lob
{
    using OrderId = std::uint64_t;
    using Price = std::int64_t;
    using Quantity = std::int64_t; // Quantity is taken to be signed integer , because intermediate subtraction can lead to logical errors
    enum class Side : std::uint8_t
    {
        Buy,
        Sell,
    };
    [[nodiscard]] constexpr std::string_view toString(Side side) noexcept
    {
        switch (side)
        {
        case Side::Buy:
            return "Buy";
        case Side::Sell:
            return "Sell";
        }
        return "Unknown";
    }
}
