#pragma once

#include <cstddef>

namespace lob {

class OrderBook {
public:
    [[nodiscard]] std::size_t orderCount() const noexcept;

private:
    std::size_t orderCount_ = 0;
};

} // namespace lob