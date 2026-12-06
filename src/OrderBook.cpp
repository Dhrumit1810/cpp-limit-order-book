#include "lob/OrderBook.hpp"

namespace lob {

std::size_t OrderBook::orderCount() const noexcept {
    return orderCount_;
}

} // namespace lob