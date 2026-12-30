// Compares the segment tree with a simple loop on random data.
#include <random>
#include "../segment_tree.h"
#include "test_util.h"

static double brute(const std::vector<double>& v, int l, int r, Op op) {
    double res = (op == Op::SUM) ? 0.0
               : (op == Op::MIN) ? std::numeric_limits<double>::infinity()
                                 : -std::numeric_limits<double>::infinity();
    for (int i = l; i <= r; i++) {
        if (op == Op::SUM) res += v[i];
        else if (op == Op::MIN) res = std::min(res, v[i]);
        else res = std::max(res, v[i]);
    }
    return res;
}

int main() {
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> val(0.0, 100.0);
    const int N = 500, TESTS = 1000;
    const Op ops[] = {Op::SUM, Op::MIN, Op::MAX};

    for (Op op : ops) {
        std::vector<double> v(N);
        for (double& x : v) x = val(rng);
        SegmentTree st(v, op);
        for (int t = 0; t < TESTS; t++) {
            if (t % 3 == 0) {                         // random point update
                int i = rng() % N;
                double nv = val(rng);
                v[i] = nv;
                st.update(i, nv);
            }
            int l = rng() % N, r = rng() % N;
            if (l > r) std::swap(l, r);
            CHECK_NEAR(st.query(l, r), brute(v, l, r, op), 1e-6);
        }
    }

    // edge cases
    SegmentTree one({5.0}, Op::SUM);
    CHECK_NEAR(one.query(0, 0), 5.0, 1e-12);
    bool thrown = false;
    try { one.query(0, 3); } catch (const std::out_of_range&) { thrown = true; }
    CHECK(thrown);
    return finish("segment tree");
}
