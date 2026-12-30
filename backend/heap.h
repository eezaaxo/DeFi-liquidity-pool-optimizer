// heap.h
// StrategyHeap: an indexed max-heap of strategies ordered by score.
//   peek        O(1)
//   insert      O(log n)
//   updateKey   O(log n)   <- possible because pos[] remembers where each id sits
//   extractMax  O(log n)
//   topK        O(k log n) (works on a copy, so the heap itself is not changed)
#pragma once
#include <cstddef>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>

struct Strategy {
    int id = 0;        // unique id (we use the pool id)
    int poolId = 0;
    double score = 0.0;
};

class StrategyHeap {
public:
    bool empty() const { return data.empty(); }
    std::size_t size() const { return data.size(); }
    bool contains(int id) const { return pos.count(id) > 0; }

    // Add a strategy. If the id already exists, its score is updated instead.
    void insert(const Strategy& s) {
        if (contains(s.id)) { updateKey(s.id, s.score); return; }
        data.push_back(s);
        pos[s.id] = data.size() - 1;
        siftUp(data.size() - 1);
    }

    // Change the score of one strategy and move it to its correct place.
    void updateKey(int id, double score) {
        auto it = pos.find(id);
        if (it == pos.end()) throw std::out_of_range("strategy id not in heap");
        std::size_t i = it->second;
        double old = data[i].score;
        data[i].score = score;
        if (score > old) siftUp(i); else siftDown(i);
    }

    const Strategy& peek() const {
        if (data.empty()) throw std::out_of_range("heap is empty");
        return data[0];
    }

    Strategy extractMax() {
        if (data.empty()) throw std::out_of_range("heap is empty");
        Strategy top = data[0];
        swapNodes(0, data.size() - 1);
        pos.erase(data.back().id);
        data.pop_back();
        if (!data.empty()) siftDown(0);
        return top;
    }

    // The k best strategies, best first.
    std::vector<Strategy> topK(std::size_t k) const {
        StrategyHeap copy = *this;
        std::vector<Strategy> result;
        while (result.size() < k && !copy.empty()) result.push_back(copy.extractMax());
        return result;
    }

private:
    std::vector<Strategy> data;
    std::unordered_map<int, std::size_t> pos;   // strategy id -> index in data

    void swapNodes(std::size_t a, std::size_t b) {
        if (a == b) return;
        std::swap(data[a], data[b]);
        pos[data[a].id] = a;
        pos[data[b].id] = b;
    }

    void siftUp(std::size_t i) {
        while (i > 0) {
            std::size_t parent = (i - 1) / 2;
            if (data[parent].score >= data[i].score) break;
            swapNodes(parent, i);
            i = parent;
        }
    }

    void siftDown(std::size_t i) {
        std::size_t n = data.size();
        while (true) {
            std::size_t left = 2 * i + 1, right = 2 * i + 2, best = i;
            if (left < n && data[left].score > data[best].score) best = left;
            if (right < n && data[right].score > data[best].score) best = right;
            if (best == i) break;
            swapNodes(i, best);
            i = best;
        }
    }
};
