// Checks BFS and Dijkstra against answers worked out by hand.
#include "../graph.h"
#include "test_util.h"

int main() {
    // Small hand-made graph
    //   A -0.01- D          A-B 0.002, B-C 0.002, C-D 0.002  (cheapest A->D = 0.006 via B, C)
    TokenGraph g;
    g.addPool("A", "B", 0.002);
    g.addPool("B", "C", 0.002);
    g.addPool("C", "D", 0.002);
    g.addPool("A", "D", 0.010);
    g.addPool("X", "Y", 0.003);                      // separate island

    Route fewest = g.fewestHops("A", "D");
    CHECK(fewest.found && fewest.hops == 1);
    CHECK(fewest.path.size() == 2 && fewest.path[0] == "A" && fewest.path[1] == "D");
    CHECK_NEAR(fewest.totalFee, 0.010, 1e-12);

    Route cheap = g.cheapestRoute("A", "D");
    CHECK(cheap.found && cheap.hops == 3);
    CHECK_NEAR(cheap.totalFee, 0.006, 1e-12);
    CHECK(cheap.path == (std::vector<std::string>{"A", "B", "C", "D"}));

    CHECK(!g.fewestHops("A", "X").found);            // no connection
    CHECK(!g.cheapestRoute("A", "X").found);
    CHECK(!g.fewestHops("A", "ZZZ").found);          // unknown token
    Route same = g.cheapestRoute("A", "A");
    CHECK(same.found && same.hops == 0 && same.totalFee == 0.0);

    // updateEdge changes the cheapest route
    g.updateEdge("A", "D", 0.001);
    CHECK(g.cheapestRoute("A", "D").hops == 1);
    bool thrown = false;
    try { g.updateEdge("A", "C", 0.1); } catch (const std::out_of_range&) { thrown = true; }
    CHECK(thrown);

    // Same pools as the simulator
    TokenGraph t;
    t.addPool("ETH", "USDC", 0.003);  t.addPool("ETH", "USDT", 0.003);
    t.addPool("USDC", "USDT", 0.0005); t.addPool("WBTC", "ETH", 0.003);
    t.addPool("ETH", "DAI", 0.003);   t.addPool("DAI", "USDC", 0.0005);
    t.addPool("LINK", "ETH", 0.01);   t.addPool("UNI", "ETH", 0.01);
    t.addPool("WBTC", "USDC", 0.01);  t.addPool("LINK", "USDC", 0.003);

    Route a = t.fewestHops("WBTC", "USDC");           // direct pool, fee 1 %
    CHECK(a.hops == 1 && std::abs(a.totalFee - 0.01) < 1e-12);
    Route b = t.cheapestRoute("WBTC", "USDC");        // WBTC > ETH > USDC = 0.6 %
    CHECK(b.hops == 2 && std::abs(b.totalFee - 0.006) < 1e-12);
    CHECK(b.path == (std::vector<std::string>{"WBTC", "ETH", "USDC"}));

    Route c = t.cheapestRoute("LINK", "DAI");         // LINK > USDC > DAI = 0.35 %
    CHECK(c.path == (std::vector<std::string>{"LINK", "USDC", "DAI"}));
    CHECK(std::abs(c.totalFee - 0.0035) < 1e-12);
    return finish("graph");
}
