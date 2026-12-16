#include "lob/MatchingEngine.hpp"

#include <stdexcept>
#include <utility>
#include <variant>

namespace lob
{
    MatchingEngine::MatchingEngine() : matchingThread_(&MatchingEngine::run, this) {}
    MatchingEngine::~MatchingEngine() { stop(); }

    bool MatchingEngine::submit(const Order &order)
    {
        return commands_.push(NewOrder{order});
    }

    bool MatchingEngine::cancel(OrderId id)
    {
        return commands_.push(CancelOrder{id});
    }

    std::optional<Event> MatchingEngine::nextEvent()
    {
        return events_.pop();
    }

    void MatchingEngine::stop()
    {
        commands_.close();
        if (matchingThread_.joinable())
        {
            matchingThread_.join();
        }
    }

    void MatchingEngine::run()
    {
        while (auto command = commands_.pop())
        {
            std::visit([this](const auto &message)
                       { handle(message); }, *command);
        }
        events_.close();
    }

    void MatchingEngine::handle(const NewOrder &command)
    {
        try
        {
            book_.addOrder(command.order, trades_);
        }
        catch (std::invalid_argument &)
        {
            publish(OrderRejected{command.order.id});
            return;
        }
        for (auto &Trade : trades_)
        {
            publish(Trade);
        }
    }

    void MatchingEngine::handle(const CancelOrder &command)
    {
        if (book_.cancelOrder(command.id))
        {
            publish(OrderCancelled{command.id});
        }
        else
        {
            publish(CancelRejected{command.id});
        }
    }

    void MatchingEngine::publish(Event event)
    {
        static_cast<void>(events_.push(std::move(event)));
    }
}