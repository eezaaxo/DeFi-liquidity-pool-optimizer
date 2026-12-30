// engine.cpp
#include "engine.h"
#include <algorithm>
#include <chrono>
#include <random>

OptimizerEngine::OptimizerEngine(std::unique_ptr<DataFeed> feed, int warmupBuckets)
    : feed_(std::move(feed)) {
    // Load some history so that window queries work from the start.
    for (int i = 0; i < warmupBuckets; i++) ingest(feed_->getSnapshot(), RiskProfile::BALANCED);
}

void OptimizerEngine::setFeed(std::unique_ptr<DataFeed> newFeed) {
    feed_ = std::move(newFeed);
}

double OptimizerEngine::riskFactor(RiskProfile p) {
    switch (p) {
        case RiskProfile::CONSERVATIVE: return 30.0;
        case RiskProfile::BALANCED:     return 10.0;
        default:                        return 1.0;
    }
}

OptimizerEngine::Metrics OptimizerEngine::computeMetrics(const Pool& pool) const {
    Metrics m;
    WindowStats w = pool.window(24);                      // last 24 hours (segment tree)
    if (w.buckets > 0 && pool.tvl() > 0.0) {
        double dailyFees = w.fees * 24.0 / w.buckets;     // scale if fewer than 24 hours exist
        m.apr = dailyFees / pool.tvl() * 365.0;
    }
    if (w.low > 0.0) m.volatility = (w.high - w.low) / w.low;
    return m;
}

void OptimizerEngine::ingest(const std::vector<PoolSnapshot>& snaps, RiskProfile profile) {
    for (const PoolSnapshot& s : snaps) {
        auto it = poolMap.find(s.poolId);
        if (it == poolMap.end()) {
            it = poolMap.emplace(s.poolId, Pool(s.poolId, s.tokenA, s.tokenB, s.feeTier)).first;
            graph.addPool(s.tokenA, s.tokenB, s.feeTier);
        } else {
            graph.updateEdge(s.tokenA, s.tokenB, s.feeTier);        // update graph edge
        }
        Pool& pool = it->second;
        pool.addSnapshot(s);                                        // segment-tree updates

        Metrics m = computeMetrics(pool);
        metrics[s.poolId] = m;
        double score = m.apr - riskFactor(profile) * m.volatility;
        if (heap.contains(s.poolId)) heap.updateKey(s.poolId, score);  // O(log n)
        else heap.insert({s.poolId, s.poolId, score});
    }
}

std::vector<RankedStrategy> OptimizerEngine::refresh(int k, RiskProfile profile) {
    ingest(feed_->getSnapshot(), profile);
    std::vector<RankedStrategy> rows;
    int rank = 1;
    for (const Strategy& s : heap.topK(static_cast<std::size_t>(std::max(0, k)))) {
        const Pool& pool = poolMap.at(s.poolId);
        const Metrics& m = metrics.at(s.poolId);
        RankedStrategy r;
        r.rank = rank++;
        r.poolId = s.poolId;
        r.pair = pool.pair();
        r.score = s.score;
        r.apr = m.apr;
        r.volatility = m.volatility;
        r.tvl = pool.tvl();
        r.feeTier = pool.feeTier();
        rows.push_back(r);
    }
    return rows;
}

WindowStats OptimizerEngine::queryWindow(int poolId, int lastK) const {
    auto it = poolMap.find(poolId);
    if (it == poolMap.end()) return WindowStats();
    return it->second.window(lastK);
}

std::vector<double> OptimizerEngine::series(int poolId, int lastK, int metric) const {
    auto it = poolMap.find(poolId);
    if (it == poolMap.end()) return {};
    return it->second.series(lastK, metric);
}

RoutePair OptimizerEngine::bestRoute(const std::string& from, const std::string& to) const {
    RoutePair rp;
    rp.fewest = graph.fewestHops(from, to);
    rp.cheapest = graph.cheapestRoute(from, to);
    return rp;
}

std::vector<std::pair<int, std::string>> OptimizerEngine::pools() const {
    std::vector<std::pair<int, std::string>> out;
    for (const auto& kv : poolMap) out.push_back({kv.first, kv.second.pair()});
    return out;
}

// ---------------------------------------------------------------- benchmark
static double elapsedMs(std::chrono::steady_clock::time_point t0) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

std::vector<BenchRow> OptimizerEngine::benchmark(int n) {
    n = std::max(1000, std::min(n, 200000));
    std::mt19937 rng(7);
    std::uniform_real_distribution<double> val(0.0, 100.0);
    std::vector<BenchRow> rows;

    // 1) Window queries: segment tree against a simple loop
    {
        const int Q = 2000;
        std::vector<double> v(n);
        for (double& x : v) x = val(rng);
        SegmentTree tree(v, Op::SUM);
        std::vector<std::pair<int, int>> qs;
        for (int i = 0; i < Q; i++) {
            int l = rng() % n, r = rng() % n;
            if (l > r) std::swap(l, r);
            qs.push_back({l, r});
        }
        volatile double sink = 0.0;
        auto t0 = std::chrono::steady_clock::now();
        for (auto& q : qs) sink = sink + tree.query(q.first, q.second);
        double treeMs = elapsedMs(t0);
        t0 = std::chrono::steady_clock::now();
        for (auto& q : qs) { double s = 0; for (int i = q.first; i <= q.second; i++) s += v[i]; sink = sink + s; }
        double naiveMs = elapsedMs(t0);
        rows.push_back({"2000 window queries", treeMs, naiveMs});
    }

    // 2) Re-ranking after score updates: heap against re-sorting everything
    {
        const int U = 100;
        std::vector<Strategy> base(n);
        StrategyHeap heap;
        for (int i = 0; i < n; i++) { base[i] = {i, i, val(rng)}; heap.insert(base[i]); }
        std::vector<std::pair<int, double>> ups;
        for (int i = 0; i < U; i++) ups.push_back({static_cast<int>(rng() % n), val(rng)});

        volatile double sink = 0.0;
        auto t0 = std::chrono::steady_clock::now();
        for (auto& u : ups) { heap.updateKey(u.first, u.second); sink = sink + heap.peek().score; }
        double heapMs = elapsedMs(t0);

        std::vector<Strategy> v = base;
        t0 = std::chrono::steady_clock::now();
        for (auto& u : ups) {
            v[u.first].score = u.second;
            std::sort(v.begin(), v.end(), [](const Strategy& a, const Strategy& b) { return a.score > b.score; });
            sink = sink + v[0].score;
        }
        double sortMs = elapsedMs(t0);
        rows.push_back({"re-rank after 100 updates", heapMs, sortMs});
    }
    return rows;
}
