// segment_tree.h
// A segment tree answers range queries (sum, min or max) in O(log n)
// and supports point updates in O(log n).
#pragma once
#include <vector>
#include <algorithm>
#include <limits>
#include <stdexcept>

enum class Op { SUM, MIN, MAX };

class SegmentTree {
public:
    SegmentTree(const std::vector<double>& values, Op op)
        : n(static_cast<int>(values.size())), op(op) {
        if (n == 0) throw std::invalid_argument("values must not be empty");
        tree.assign(4 * n, identity());
        build(1, 0, n - 1, values);
    }

    // Result of the operation over positions l..r (both included).
    double query(int l, int r) const {
        if (l < 0 || r >= n || l > r) throw std::out_of_range("bad range");
        return query(1, 0, n - 1, l, r);
    }

    // Set position i to a new value.
    void update(int i, double value) {
        if (i < 0 || i >= n) throw std::out_of_range("bad index");
        update(1, 0, n - 1, i, value);
    }

    int size() const { return n; }

private:
    int n;
    Op op;
    std::vector<double> tree;  // tree[1] is the root

    // Value that does not change the result: 0 for sum, +inf for min, -inf for max.
    double identity() const {
        if (op == Op::SUM) return 0.0;
        if (op == Op::MIN) return std::numeric_limits<double>::infinity();
        return -std::numeric_limits<double>::infinity();
    }

    double combine(double a, double b) const {
        if (op == Op::SUM) return a + b;
        if (op == Op::MIN) return std::min(a, b);
        return std::max(a, b);
    }

    void build(int node, int lo, int hi, const std::vector<double>& v) {
        if (lo == hi) { tree[node] = v[lo]; return; }
        int mid = (lo + hi) / 2;
        build(2 * node, lo, mid, v);
        build(2 * node + 1, mid + 1, hi, v);
        tree[node] = combine(tree[2 * node], tree[2 * node + 1]);
    }

    double query(int node, int lo, int hi, int l, int r) const {
        if (r < lo || hi < l) return identity();          // no overlap
        if (l <= lo && hi <= r) return tree[node];        // full overlap
        int mid = (lo + hi) / 2;                          // partial overlap
        return combine(query(2 * node, lo, mid, l, r),
                       query(2 * node + 1, mid + 1, hi, l, r));
    }

    void update(int node, int lo, int hi, int i, double value) {
        if (lo == hi) { tree[node] = value; return; }
        int mid = (lo + hi) / 2;
        if (i <= mid) update(2 * node, lo, mid, i, value);
        else          update(2 * node + 1, mid + 1, hi, i, value);
        tree[node] = combine(tree[2 * node], tree[2 * node + 1]);
    }
};
