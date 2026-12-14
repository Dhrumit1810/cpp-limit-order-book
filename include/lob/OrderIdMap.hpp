#pragma once

#include <limits>
#include <vector>
#include <utility>
#include <cassert>
#include <cstddef>

#include "lob/OrderPool.hpp"
#include "lob/Types.hpp"

namespace lob
{
    class OrderIdMap
    {
    public:
        [[nodiscard]] OrderIndex find(OrderId id) const noexcept
        {
            std::size_t i = locate(id);
            return i == kNotFound ? kNoOrder : cells_[i].slot;
        }

        [[nodiscard]] bool contains(OrderId id) const noexcept
        {
            return find(id) != kNoOrder;
        }
        void insert(OrderId id, OrderIndex slot)
        {
            assert(slot != kNoOrder && !contains(id));
            if ((size_ + 1) * 2 > cells_.size())
            {
                grow();
            }
            place(id, slot);
            ++size_;
        }
        bool erase(OrderId id) noexcept
        {
            std::size_t hole = locate(id);
            if (hole == kNotFound)
            {
                return false;
            }
            for (std::size_t i = next(hole); cells_[i].slot != kNoOrder; i = next(i))
            {
                const std::size_t fromHome = (i - home(cells_[i].id)) & mask_;
                const std::size_t fromHole = (i - hole) & mask_;
                if (fromHome >= fromHole)
                {
                    cells_[hole] = cells_[i];
                    hole = i;
                }
            }
            cells_[hole] = Cell{};
            --size_;
            return true;
        }
        [[nodiscard]] std::size_t size() const noexcept
        {
            return size_;
        }

    private:
        struct Cell
        {
            OrderId id{0};
            OrderIndex slot{kNoOrder};
        };

        static constexpr std::size_t kNotFound = std::numeric_limits<std::size_t>::max();

        [[nodiscard]] std::size_t locate(OrderId id) const noexcept
        {
            if (cells_.empty())
            {
                return kNotFound;
            }
            for (std::size_t i = home(id);; i = next(i))
            {
                if (cells_[i].slot == kNoOrder)
                {
                    return kNotFound;
                }
                if (cells_[i].id == id)
                {
                    return i;
                }
            }
        }

        [[nodiscard]] std::size_t home(OrderId id) const noexcept
        {
            return static_cast<std::size_t>((id * 0x9E3779B97F4A7C15ULL) >> shift_);
        }

        [[nodiscard]] std::size_t next(std::size_t i) const noexcept
        {
            return (i + 1) & mask_;
        }

        void place(OrderId id, OrderIndex slot) noexcept
        {
            std::size_t i = home(id);
            while (cells_[i].slot != kNoOrder)
            {
                i = next(i);
            }
            cells_[i] = Cell{id, slot};
        }

        void grow()
        {
            std::vector<Cell> old = std::move(cells_);
            const std::size_t capacity = old.empty() ? 16 : old.size() * 2;
            cells_.assign(capacity, Cell{});
            mask_ = capacity - 1;
            shift_ = old.empty() ? 60 : shift_ - 1;
            for (Cell &cell : old)
            {
                if (cell.slot != kNoOrder)
                {
                    place(cell.id, cell.slot);
                }
            }
        }

        std::vector<Cell> cells_;
        std::size_t size_{0};
        std::size_t mask_{0};
        std::size_t shift_{64};
    };
}