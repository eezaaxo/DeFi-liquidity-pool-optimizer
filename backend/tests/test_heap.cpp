// Compares the indexed heap with a sorted reference.
#include <algorithm>
#include <map>
#include <random>
#include "../heap.h"
#include "test_util.h"

int main() {
    std::mt19937 rng(1);
    std::uniform_real_distribution<double> val(-50.0, 50.0);

    StrategyHeap heap;
    std::map<int, double> ref;                     // id -> score
    for (int step = 0; step < 3000; step++) {
        int id = rng() % 200;
        double score = val(rng);
        if (heap.contains(id) && step % 2 == 0) heap.updateKey(id, score);
        else heap.insert({id, id, score});
        ref[id] = score;

        double best = -1e18;
        for (auto& kv : ref) best = std::max(best, kv.second);
        CHECK_NEAR(heap.peek().score, best, 1e-12);
    }
    CHECK(heap.size() == ref.size());

    // topK must equal the k best scores of the reference
    std::vector<double> scores;
    for (auto& kv : ref) scores.push_back(kv.second);
    std::sort(scores.begin(), scores.end(), std::greater<double>());
    std::vector<Strategy> top = heap.topK(10);
    CHECK(top.size() == 10);
    for (int i = 0; i < 10; i++) CHECK_NEAR(top[i].score, scores[i], 1e-12);
    CHECK(heap.size() == ref.size());              // topK does not change the heap

    // extracting everything must give a sorted list
    std::vector<double> out;
    while (!heap.empty()) out.push_back(heap.extractMax().score);
    CHECK(out.size() == scores.size());
    for (std::size_t i = 0; i < out.size(); i++) CHECK_NEAR(out[i], scores[i], 1e-12);

    // errors
    bool thrown = false;
    try { heap.peek(); } catch (const std::out_of_range&) { thrown = true; }
    CHECK(thrown);
    thrown = false;
    try { heap.updateKey(999, 1.0); } catch (const std::out_of_range&) { thrown = true; }
    CHECK(thrown);
    return finish("heap");
}
