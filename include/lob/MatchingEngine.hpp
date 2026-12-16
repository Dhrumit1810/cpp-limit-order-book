#pragma once

#include <optional>
#include <thread>
#include <vector>

#include "lob/BlockingQueue.hpp"
#include "lob/Messages.hpp"
#include "lob/Order.hpp"
#include "lob/OrderBook.hpp"
#include "lob/Trade.hpp"
#include "lob/Types.hpp"

namespace lob
{
    class MatchingEngine
    {
    public:
        MatchingEngine();
        ~MatchingEngine();

        MatchingEngine(const MatchingEngine &) = delete;
        MatchingEngine &operator=(const MatchingEngine &) = delete;

        [[nodiscard]] bool submit(const Order &order);
        [[nodiscard]] bool cancel(OrderId id);

        [[nodiscard]] std::optional<Event> nextEvent();

        void stop();

    private:
        void run();
        void handle(const NewOrder &Command);
        void handle(const CancelOrder &Command);
        void publish(Event event);

        BlockingQueue<Command> commands_;
        BlockingQueue<Event> events_;

        OrderBook book_;
        std::vector<Trade> trades_;

        std::thread matchingThread_;
    };
}