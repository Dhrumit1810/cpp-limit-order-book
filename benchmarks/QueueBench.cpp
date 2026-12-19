#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <vector>
#include <thread>

#include "lob/BlockingQueue.hpp"
#include "lob/SpscQueue.hpp"

namespace
{
    using Clock = std::chrono::steady_clock;

    constexpr std::int64_t kItems = 10'000'000;
    constexpr int kRuns = 5;

    constexpr std::int64_t kExpectedSum = kItems * (kItems - 1) / 2;

    double nsPerItem(Clock::duration elapsed, std::int64_t sum)
    {
        if (sum != kExpectedSum)
        {
            std::cerr << "Wrong sum " << sum << ": items were lost or duplicated\n";
            std::exit(1);
        }
        return std::chrono::duration<double, std::nano>(elapsed).count() / kItems;
    }

    double runBlockingQueue()
    {
        lob::BlockingQueue<std::int64_t> queue;
        const auto start = Clock::now();

        std::thread producer([&queue]
                             {
            for (std::int64_t i = 0; i < kItems; ++i)
            {
                static_cast<void>(queue.push(i));   
            } });

        std::int64_t sum = 0;
        for (std::int64_t received = 0; received < kItems; ++received)
        {
            sum += *queue.pop();
        }
        producer.join();
        return nsPerItem(Clock::now() - start, sum);
    }

    double runSpscQueue()
    {
        lob::SpscQueue<std::int64_t> queue(1024);
        const auto start = Clock::now();

        std::thread producer([&queue]
                             {
            for (std::int64_t i = 0; i < kItems; ++i)
            {
                while (!queue.tryPush(i))
                {
                    
                }
            } });

        std::int64_t sum = 0;
        for (std::int64_t received = 0; received < kItems;)
        {
            if (const auto item = queue.tryPop())
            {
                sum += *item;
                ++received;
            }
        }
        producer.join();
        return nsPerItem(Clock::now() - start, sum);
    }

    void report(const char *name, double (*run)())
    {
        std::vector<double> results;
        for (int i = 0; i < kRuns; ++i)
        {
            results.push_back(run());
        }
        std::vector<double> sorted = results;
        std::sort(sorted.begin(), sorted.end());

        std::cout << name << sorted[kRuns / 2] << " ns per item   (runs:";
        for (const double result : results)
        {
            std::cout << ' ' << result;
        }
        std::cout << ")\n";
    }
}

int main()
{
    std::cout << "Passing " << kItems << " items from one thread to another, median of " << kRuns << " runs\n";
    report("BlockingQueue: ", runBlockingQueue);
    report("SpscQueue:     ", runSpscQueue);
}
