// End-to-end test of the engine (without Java).
#include <algorithm>
#include "../engine.h"
#include "test_util.h"

int main() {
    OptimizerEngine engine(std::unique_ptr<DataFeed>(new SimulatedFeed(5)), 48);

    // ranking
    std::vector<RankedStrategy> rows = engine.refresh(10, RiskProfile::BALANCED);
    CHECK(rows.size() == 10);
    for (std::size_t i = 0; i + 1 < rows.size(); i++) CHECK(rows[i].score >= rows[i + 1].score);
    for (const RankedStrategy& r : rows) {
        CHECK_NEAR(r.score, r.apr - OptimizerEngine::riskFactor(RiskProfile::BALANCED) * r.volatility, 1e-9);
        CHECK(r.apr > 0.0 && r.volatility >= 0.0 && r.tvl > 0.0);
    }
    CHECK(engine.refresh(3, RiskProfile::AGGRESSIVE).size() == 3);

    // window query must equal a plain loop over the raw series
    std::vector<double> fees = engine.series(0, 30, 0);
    CHECK(fees.size() == 30);
    double sum = 0.0;
    for (double f : fees) sum += f;
    WindowStats w = engine.queryWindow(0, 30);
    CHECK(w.buckets == 30);
    CHECK_NEAR(w.fees, sum, 1e-6 * std::max(1.0, sum));
    std::vector<double> prices = engine.series(0, 30, 1);
    CHECK_NEAR(w.high, *std::max_element(prices.begin(), prices.end()), 1e-9);
    CHECK_NEAR(w.low, *std::min_element(prices.begin(), prices.end()), 1e-9);
    CHECK(engine.queryWindow(999, 10).buckets == 0);          // unknown pool

    // risk profiles change the ranking order (stable pools win for conservative users)
    int conservativeTop = engine.refresh(1, RiskProfile::CONSERVATIVE)[0].poolId;
    CHECK(conservativeTop == 2 || conservativeTop == 5);   // USDC/USDT or DAI/USDC

    // routes
    RoutePair rp = engine.bestRoute("WBTC", "USDC");
    CHECK(rp.fewest.found && rp.fewest.hops == 1);
    CHECK(rp.cheapest.found && rp.cheapest.hops == 2);
    CHECK(!engine.bestRoute("WBTC", "NOPE").fewest.found);
    CHECK(engine.tokens().size() == 7);
    CHECK(engine.pools().size() == 10);

    // history stays correct after the buckets are full (compaction)
    for (int i = 0; i < 2100; i++) engine.refresh(1, RiskProfile::BALANCED);
    CHECK(engine.queryWindow(0, 24).buckets == 24);
    fees = engine.series(0, 24, 0);
    sum = 0.0;
    for (double f : fees) sum += f;
    CHECK_NEAR(engine.queryWindow(0, 24).fees, sum, 1e-6 * std::max(1.0, sum));

    // live feed
    PoolSnapshot s;
    CHECK(parseSnapshotRow("0|ETH|USDC|0.003|3000|1000000|3000|50000000", s));
    CHECK(s.poolId == 0 && s.tokenA == "ETH" && std::abs(s.tvl - 5e7) < 1);
    CHECK(!parseSnapshotRow("bad row", s));
    std::unique_ptr<LiveApiFeed> live(new LiveApiFeed());
    live->setSnapshots({s});
    engine.setFeed(std::move(live));
    CHECK(engine.feedName() == "Live API feed");
    CHECK(engine.refresh(5, RiskProfile::BALANCED).size() >= 1);

    // benchmark: the data structures must be faster than the naive methods
    std::vector<BenchRow> bench = OptimizerEngine::benchmark(50000);
    CHECK(bench.size() == 2);
    for (const BenchRow& b : bench) CHECK(b.structureMs < b.naiveMs);
    return finish("engine");
}
