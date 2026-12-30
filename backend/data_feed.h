// data_feed.h
// DataFeed (abstract) supplies one snapshot per pool each time it is asked.
//   SimulatedFeed : built-in random-walk simulator (default, works offline)
//   LiveApiFeed   : receives rows that the Java side fetched from a public API
#pragma once
#include <cmath>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>

struct PoolSnapshot {
    int poolId = 0;
    std::string tokenA, tokenB;
    double feeTier = 0.0;   // for example 0.003 = 0.3 %
    double price = 0.0;     // price of tokenA in tokenB
    double volume = 0.0;    // traded volume in this hour (in dollars)
    double fees = 0.0;      // fees earned in this hour (in dollars)
    double tvl = 0.0;       // total value locked (in dollars)
};

class DataFeed {
public:
    virtual ~DataFeed() {}
    virtual std::vector<PoolSnapshot> getSnapshot() = 0;
    virtual std::string getName() const = 0;
};

class SimulatedFeed : public DataFeed {
public:
    explicit SimulatedFeed(unsigned seed = 12345) : rng(seed) {
        //            id  A       B       fee     price     tvl      volRatio sigma
        add(0, "ETH",  "USDC", 0.0030, 3000.0,  180e6, 0.012, 0.0040);
        add(1, "ETH",  "USDT", 0.0030, 3000.0,  120e6, 0.010, 0.0040);
        add(2, "USDC", "USDT", 0.0005,    1.0,  250e6, 0.050, 0.0002);
        add(3, "WBTC", "ETH",  0.0030,   20.0,   90e6, 0.008, 0.0040);
        add(4, "ETH",  "DAI",  0.0030, 3000.0,   60e6, 0.009, 0.0040);
        add(5, "DAI",  "USDC", 0.0005,    1.0,   80e6, 0.045, 0.0002);
        add(6, "LINK", "ETH",  0.0100,  0.006,   15e6, 0.010, 0.0080);
        add(7, "UNI",  "ETH",  0.0100,  0.002,   12e6, 0.011, 0.0090);
        add(8, "WBTC", "USDC", 0.0100, 60000.0,  30e6, 0.006, 0.0050);
        add(9, "LINK", "USDC", 0.0030,   18.0,   20e6, 0.014, 0.0070);
    }

    // One simulated hour for every pool.
    std::vector<PoolSnapshot> getSnapshot() override {
        std::normal_distribution<double> n01(0.0, 1.0);
        std::vector<PoolSnapshot> out;
        for (Cfg& c : cfgs) {
            c.price *= std::exp(c.sigma * n01(rng));
            c.tvl *= std::exp(0.0005 * n01(rng));
            double volume = c.tvl * c.volRatio * std::exp(0.3 * n01(rng) - 0.045);
            PoolSnapshot s;
            s.poolId = c.id; s.tokenA = c.a; s.tokenB = c.b; s.feeTier = c.fee;
            s.price = c.price; s.volume = volume; s.fees = volume * c.fee; s.tvl = c.tvl;
            out.push_back(s);
        }
        return out;
    }

    std::string getName() const override { return "Simulated feed"; }

private:
    struct Cfg { int id; std::string a, b; double fee, price, tvl, volRatio, sigma; };
    std::vector<Cfg> cfgs;
    std::mt19937 rng;
    void add(int id, const char* a, const char* b, double fee, double price,
             double tvl, double volRatio, double sigma) {
        cfgs.push_back({id, a, b, fee, price, tvl, volRatio, sigma});
    }
};

// Parse one row: poolId|tokenA|tokenB|feeTier|price|volume|fees|tvl
// (plain string code on purpose: no iostream, which is not safe to start inside a Windows JNI library)
inline bool parseSnapshotRow(const std::string& row, PoolSnapshot& out) {
    std::vector<std::string> p;
    std::string::size_type begin = 0;
    while (true) {
        std::string::size_type bar = row.find('|', begin);
        if (bar == std::string::npos) { p.push_back(row.substr(begin)); break; }
        p.push_back(row.substr(begin, bar - begin));
        begin = bar + 1;
    }
    if (p.size() != 8) return false;
    char* end = nullptr;
    out.poolId = std::atoi(p[0].c_str());
    out.tokenA = p[1];
    out.tokenB = p[2];
    double* fields[] = {&out.feeTier, &out.price, &out.volume, &out.fees, &out.tvl};
    for (int i = 0; i < 5; i++) {
        *fields[i] = std::strtod(p[3 + i].c_str(), &end);
        if (end == p[3 + i].c_str()) return false;
    }
    return !out.tokenA.empty() && !out.tokenB.empty() && out.tvl > 0.0;
}

class LiveApiFeed : public DataFeed {
public:
    // Java fetches the data from a public API and passes the rows here.
    void setSnapshots(const std::vector<PoolSnapshot>& s) { latest = s; }
    std::vector<PoolSnapshot> getSnapshot() override { return latest; }
    std::string getName() const override { return "Live API feed"; }
private:
    std::vector<PoolSnapshot> latest;
};
