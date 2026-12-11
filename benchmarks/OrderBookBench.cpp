// Benchmark harness for lob::OrderBook.
//
// Replays a deterministic, pre-generated workload of adds, cancels and
// aggressive (crossing) orders, then reports:
//   - throughput: operations per second (no per-operation timing overhead)
//   - latency:    per-operation percentiles (p50, p90, p99, p99.9, max)
//   - a checksum of all results, so the compiler can't optimise the work away
//     and so later optimisations can prove they produce identical results.

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <random>
#include <vector>

#include "lob/Order.hpp"
#include "lob/OrderBook.hpp"
#include "lob/Trade.hpp"
#include "lob/Types.hpp"

namespace
{

    using Clock = std::chrono::steady_clock;
    using Nanos = std::chrono::nanoseconds::rep;

    enum class OpType : std::uint8_t
    {
        Add,
        Cancel
    };

    struct Operation
    {
        OpType type{OpType::Add};
        lob::Order order{};       // used by Add
        lob::OrderId cancelId{0}; // used by Cancel
    };

    class Random
    {
    public:
        explicit Random(std::uint64_t seed) : rng_(seed) {}

        std::int64_t between(std::int64_t lo, std::int64_t hi)
        {
            const auto span = static_cast<std::uint64_t>(hi - lo + 1);
            return lo + static_cast<std::int64_t>(rng_() % span);
        }

    private:
        std::mt19937_64 rng_;
    };

    std::vector<Operation> makeWorkload(std::size_t count, std::uint64_t seed)
    {
        Random random(seed);
        constexpr lob::Price mid = 10'000;
        constexpr std::size_t targetLive = 10'000;

        std::vector<Operation> ops;
        ops.reserve(count);
        std::vector<lob::OrderId> live;
        lob::OrderId nextId = 1;

        while (ops.size() < count)
        {
            const std::int64_t roll = random.between(0, 99);
            const std::int64_t cancelPercent = live.size() > targetLive ? 55 : 35;

            if (roll < cancelPercent && !live.empty())
            {
                const auto i = static_cast<std::size_t>(
                    random.between(0, static_cast<std::int64_t>(live.size()) - 1));
                ops.push_back({.type = OpType::Cancel, .order = {}, .cancelId = live[i]});
                live[i] = live.back();
                live.pop_back();
                continue;
            }

            const bool buy = random.between(0, 1) == 1;
            const bool aggressive = roll >= 90;
            const lob::Price offset = aggressive ? random.between(0, 10) : random.between(1, 50);
            lob::Price price = 0;
            if (aggressive)
            {
                price = buy ? mid + offset : mid - offset;
            }
            else
            {
                price = buy ? mid - offset : mid + offset;
            }

            const lob::Order order{
                .id = nextId,
                .side = buy ? lob::Side::Buy : lob::Side::Sell,
                .price = price,
                .quantity = random.between(1, 100),
            };
            ops.push_back({.type = OpType::Add, .order = order, .cancelId = 0});
            live.push_back(nextId);
            ++nextId;
        }
        return ops;
    }

    struct RunResult
    {
        double seconds{0.0};
        std::uint64_t trades{0};
        std::uint64_t checksum{0};
        std::size_t resting{0};
    };

    void mix(std::uint64_t &h, std::uint64_t value)
    {
        h ^= value + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
    }

    void apply(lob::OrderBook &book, const Operation &op, std::vector<lob::Trade> &trades, RunResult &result)
    {
        if (op.type == OpType::Add)
        {
            book.addOrder(op.order, trades);
            result.trades += trades.size();
            for (const lob::Trade &t : trades)
            {
                mix(result.checksum, t.restingOrderId);
                mix(result.checksum, static_cast<std::uint64_t>(t.price));
                mix(result.checksum, static_cast<std::uint64_t>(t.quantity));
            }
        }
        else
        {
            mix(result.checksum, book.cancelOrder(op.cancelId) ? 1U : 0U);
        }
    }

    RunResult runThroughput(const std::vector<Operation> &ops, std::size_t warmup)
    {
        lob::OrderBook book;
        std::vector<lob::Trade> trades;
        RunResult ignored;
        for (std::size_t i = 0; i < warmup; ++i)
        {
            apply(book, ops[i], trades, ignored);
        }

        RunResult result;
        const auto start = Clock::now();
        for (std::size_t i = warmup; i < ops.size(); ++i)
        {
            apply(book, ops[i], trades, result);
        }
        const auto end = Clock::now();

        result.seconds = std::chrono::duration<double>(end - start).count();
        result.resting = book.orderCount();
        return result;
    }

    // Latency: time every operation individually.
    std::vector<Nanos> runLatency(const std::vector<Operation> &ops, std::size_t warmup, RunResult &result)
    {
        lob::OrderBook book;
        std::vector<lob::Trade> trades;
        RunResult ignored;
        for (std::size_t i = 0; i < warmup; ++i)
        {
            apply(book, ops[i], trades, ignored);
        }

        std::vector<Nanos> samples;
        samples.reserve(ops.size() - warmup);
        for (std::size_t i = warmup; i < ops.size(); ++i)
        {
            const auto t0 = Clock::now();
            apply(book, ops[i], trades, result);
            const auto t1 = Clock::now();
            samples.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count());
        }
        result.resting = book.orderCount();
        return samples;
    }

    Nanos percentile(const std::vector<Nanos> &sorted, double p)
    {
        const auto index = static_cast<std::size_t>(p * static_cast<double>(sorted.size() - 1));
        return sorted[index];
    }

} // namespace

int main()
{
#ifndef NDEBUG
    std::cout << "WARNING: not a Release build (NDEBUG is not defined).\n"
                 "         Numbers from unoptimised builds are meaningless.\n\n";
#endif

    constexpr std::size_t kWarmup = 100'000;
    constexpr std::size_t kMeasured = 1'000'000;
    constexpr std::uint64_t kSeed = 42;
    constexpr int kRuns = 5;

    const auto ops = makeWorkload(kWarmup + kMeasured, kSeed);

    // Several throughput runs on fresh books; report the median.
    std::vector<RunResult> runs;
    for (int r = 0; r < kRuns; ++r)
    {
        runs.push_back(runThroughput(ops, kWarmup));
    }
    std::sort(runs.begin(), runs.end(),
              [](const RunResult &a, const RunResult &b)
              { return a.seconds < b.seconds; });
    const RunResult &median = runs[runs.size() / 2];

    RunResult latencyResult;
    auto samples = runLatency(ops, kWarmup, latencyResult);
    std::sort(samples.begin(), samples.end());

    const double opsPerSec = static_cast<double>(kMeasured) / median.seconds;
    const double nsPerOp = median.seconds * 1e9 / static_cast<double>(kMeasured);

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Compiler:   " << __VERSION__ << '\n';
    std::cout << "Workload:   " << kMeasured << " operations (~50% new orders, ~50% cancels, ~10% aggressive), "
              << kWarmup << " warm-up, seed " << kSeed << "\n\n";
    std::cout << "Throughput: " << opsPerSec / 1e6 << " million ops/sec  (" << nsPerOp
              << " ns/op on average, median of " << kRuns << " runs)\n";
    std::cout << "Latency per operation (ns):  p50 " << percentile(samples, 0.50)
              << "  p90 " << percentile(samples, 0.90)
              << "  p99 " << percentile(samples, 0.99)
              << "  p99.9 " << percentile(samples, 0.999)
              << "  max " << samples.back() << "\n\n";
    std::cout << "Trades: " << median.trades << "   Resting orders at end: " << median.resting
              << "   Checksum: " << std::hex << median.checksum << std::dec << '\n';

    if (latencyResult.checksum != median.checksum)
    {
        std::cout << "ERROR: checksums differ between runs; the engine is not deterministic\n";
        return 1;
    }
    return 0;
}