// pool.h
// Pool stores the history of one liquidity pool in four segment trees:
//   fees (sum), volume (sum), price minimum, price maximum.
// One bucket = one hour. A new snapshot is a point update (O(log n)).
// When the buckets are full, the oldest half is dropped and the trees are rebuilt.
#pragma once
#include <algorithm>
#include <limits>
#include <string>
#include <vector>
#include "data_feed.h"
#include "segment_tree.h"

struct WindowStats {
    int buckets = 0;       // how many hours were really used
    double fees = 0.0;
    double volume = 0.0;
    double high = 0.0;     // highest price in the window
    double low = 0.0;      // lowest price in the window
};

class Pool {
public:
    Pool(int id, const std::string& a, const std::string& b, double feeTier, int capacity = 2048)
        : id_(id), a_(a), b_(b), fee_(feeTier), cap(capacity),
          feeTree(std::vector<double>(capacity, 0.0), Op::SUM),
          volTree(std::vector<double>(capacity, 0.0), Op::SUM),
          minTree(std::vector<double>(capacity, INF), Op::MIN),
          maxTree(std::vector<double>(capacity, -INF), Op::MAX) {}

    int id() const { return id_; }
    const std::string& tokenA() const { return a_; }
    const std::string& tokenB() const { return b_; }
    std::string pair() const { return a_ + "/" + b_; }
    double feeTier() const { return fee_; }
    double tvl() const { return tvl_; }
    int count() const { return static_cast<int>(fees.size()); }

    void addSnapshot(const PoolSnapshot& s) {
        if (count() == cap) compact();
        int i = count();
        fees.push_back(s.fees);
        volume.push_back(s.volume);
        price.push_back(s.price);
        feeTree.update(i, s.fees);
        volTree.update(i, s.volume);
        minTree.update(i, s.price);
        maxTree.update(i, s.price);
        tvl_ = s.tvl;
    }

    // Statistics of the last `lastK` hours.
    WindowStats window(int lastK) const {
        WindowStats w;
        int n = count();
        if (n == 0 || lastK <= 0) return w;
        int k = std::min(lastK, n);
        int l = n - k, r = n - 1;
        w.buckets = k;
        w.fees = feeTree.query(l, r);
        w.volume = volTree.query(l, r);
        w.high = maxTree.query(l, r);
        w.low = minTree.query(l, r);
        return w;
    }

    // Raw values of the last `lastK` hours. metric: 0 = fees, 1 = price, 2 = volume
    std::vector<double> series(int lastK, int metric) const {
        const std::vector<double>& src = metric == 0 ? fees : (metric == 1 ? price : volume);
        int n = count();
        int k = std::max(0, std::min(lastK, n));
        return std::vector<double>(src.end() - k, src.end());
    }

private:
    static constexpr double INF = std::numeric_limits<double>::infinity();
    int id_;
    std::string a_, b_;
    double fee_;
    double tvl_ = 0.0;
    int cap;
    std::vector<double> fees, volume, price;   // raw history (for charts)
    SegmentTree feeTree, volTree, minTree, maxTree;

    void compact() {
        int drop = cap / 2;
        fees.erase(fees.begin(), fees.begin() + drop);
        volume.erase(volume.begin(), volume.begin() + drop);
        price.erase(price.begin(), price.begin() + drop);
        rebuild();
    }

    void rebuild() {
        std::vector<double> f(cap, 0.0), v(cap, 0.0), lo(cap, INF), hi(cap, -INF);
        for (int i = 0; i < count(); i++) { f[i] = fees[i]; v[i] = volume[i]; lo[i] = hi[i] = price[i]; }
        feeTree = SegmentTree(f, Op::SUM);
        volTree = SegmentTree(v, Op::SUM);
        minTree = SegmentTree(lo, Op::MIN);
        maxTree = SegmentTree(hi, Op::MAX);
    }
};
