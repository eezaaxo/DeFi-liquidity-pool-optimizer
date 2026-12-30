// engine.h
// OptimizerEngine joins everything together:
//   DataFeed  ->  Pool (segment trees)  ->  score  ->  StrategyHeap
//                                        ->  TokenGraph (routes)
#pragma once
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include "data_feed.h"
#include "graph.h"
#include "heap.h"
#include "pool.h"

enum class RiskProfile { CONSERVATIVE = 0, BALANCED = 1, AGGRESSIVE = 2 };

struct RankedStrategy {
    int rank = 0;
    int poolId = 0;
    std::string pair;
    double score = 0.0;
    double apr = 0.0;         // yearly return from fees (0.30 = 30 %)
    double volatility = 0.0;  // (highest - lowest price) / lowest price over 24 hours
    double tvl = 0.0;
    double feeTier = 0.0;
};

struct RoutePair { Route fewest; Route cheapest; };

struct BenchRow {
    std::string label;
    double structureMs = 0.0;
    double naiveMs = 0.0;
};

class OptimizerEngine {
public:
    // warmupBuckets = how many simulated hours of history to load at start.
    explicit OptimizerEngine(std::unique_ptr<DataFeed> feed, int warmupBuckets = 48);

    void setFeed(std::unique_ptr<DataFeed> newFeed);
    DataFeed* feed() const { return feed_.get(); }
    std::string feedName() const { return feed_->getName(); }

    // Fetch a new snapshot, update the trees, heap and graph, return the top k.
    std::vector<RankedStrategy> refresh(int k, RiskProfile profile);

    WindowStats queryWindow(int poolId, int lastK) const;
    std::vector<double> series(int poolId, int lastK, int metric) const;
    RoutePair bestRoute(const std::string& from, const std::string& to) const;
    std::vector<std::string> tokens() const { return graph.tokens(); }
    std::vector<std::pair<int, std::string>> pools() const;

    // Speed test: data structures against naive loops / full re-sorting.
    static std::vector<BenchRow> benchmark(int n);

    // Risk factor used in: score = apr - riskFactor * volatility
    static double riskFactor(RiskProfile p);

private:
    struct Metrics { double apr = 0.0, volatility = 0.0; };

    std::unique_ptr<DataFeed> feed_;
    std::map<int, Pool> poolMap;
    StrategyHeap heap;
    TokenGraph graph;
    std::map<int, Metrics> metrics;

    void ingest(const std::vector<PoolSnapshot>& snaps, RiskProfile profile);
    Metrics computeMetrics(const Pool& pool) const;
};
