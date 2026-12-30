// graph.h
// TokenGraph: tokens are vertices, pools are edges, the edge weight is the pool fee.
//   fewestHops     BFS       O(V + E)
//   cheapestRoute  Dijkstra  O((V + E) log V)  (fees are never negative)
// The total fee of a route is the sum of the fees of its pools (a simple estimate).
#pragma once
#include <algorithm>
#include <limits>
#include <queue>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

struct Route {
    bool found = false;
    std::vector<std::string> path;   // token names from start to end
    double totalFee = 0.0;
    int hops = 0;                    // number of swaps
};

// Small binary min-heap used by Dijkstra (written by hand on purpose).
class MinHeap {
public:
    struct Item { double dist; int node; };
    bool empty() const { return h.empty(); }
    void push(double dist, int node) {
        h.push_back({dist, node});
        std::size_t i = h.size() - 1;
        while (i > 0) {
            std::size_t p = (i - 1) / 2;
            if (h[p].dist <= h[i].dist) break;
            std::swap(h[p], h[i]);
            i = p;
        }
    }
    Item pop() {
        Item top = h[0];
        h[0] = h.back();
        h.pop_back();
        std::size_t i = 0, n = h.size();
        while (true) {
            std::size_t l = 2 * i + 1, r = 2 * i + 2, m = i;
            if (l < n && h[l].dist < h[m].dist) m = l;
            if (r < n && h[r].dist < h[m].dist) m = r;
            if (m == i) break;
            std::swap(h[i], h[m]);
            i = m;
        }
        return top;
    }
private:
    std::vector<Item> h;
};

class TokenGraph {
public:
    // Add a pool between two tokens. If the pair already exists, keep the lower fee.
    void addPool(const std::string& a, const std::string& b, double fee) {
        int u = ensure(a), v = ensure(b);
        Edge* e = findEdge(u, v);
        if (e) {
            double f = std::min(e->fee, fee);
            setFee(u, v, f);
        } else {
            adj[u].push_back({v, fee});
            adj[v].push_back({u, fee});
        }
    }

    // Set the fee of an existing pool exactly.
    void updateEdge(const std::string& a, const std::string& b, double fee) {
        int u = idOf(a), v = idOf(b);
        if (u < 0 || v < 0 || !findEdge(u, v)) throw std::out_of_range("no such pool in graph");
        setFee(u, v, fee);
    }

    bool hasToken(const std::string& name) const { return idOf(name) >= 0; }
    const std::vector<std::string>& tokens() const { return names; }

    Route fewestHops(const std::string& from, const std::string& to) const {
        int s = idOf(from), t = idOf(to);
        if (s < 0 || t < 0) return Route();
        std::vector<int> prev(names.size(), -1);
        std::vector<bool> seen(names.size(), false);
        std::queue<int> q;
        q.push(s);
        seen[s] = true;
        while (!q.empty()) {
            int u = q.front(); q.pop();
            if (u == t) break;
            for (const Edge& e : adj[u]) {
                if (!seen[e.to]) { seen[e.to] = true; prev[e.to] = u; q.push(e.to); }
            }
        }
        if (!seen[t]) return Route();
        return build(prev, s, t);
    }

    Route cheapestRoute(const std::string& from, const std::string& to) const {
        int s = idOf(from), t = idOf(to);
        if (s < 0 || t < 0) return Route();
        const double INF = std::numeric_limits<double>::infinity();
        std::vector<double> dist(names.size(), INF);
        std::vector<int> prev(names.size(), -1);
        MinHeap heap;
        dist[s] = 0.0;
        heap.push(0.0, s);
        while (!heap.empty()) {
            MinHeap::Item it = heap.pop();
            if (it.dist > dist[it.node]) continue;          // old entry, skip
            if (it.node == t) break;
            for (const Edge& e : adj[it.node]) {
                double nd = it.dist + e.fee;
                if (nd < dist[e.to]) { dist[e.to] = nd; prev[e.to] = it.node; heap.push(nd, e.to); }
            }
        }
        if (dist[t] == INF) return Route();
        return build(prev, s, t);
    }

private:
    struct Edge { int to; double fee; };
    std::unordered_map<std::string, int> index;
    std::vector<std::string> names;
    std::vector<std::vector<Edge>> adj;

    int idOf(const std::string& n) const {
        auto it = index.find(n);
        return it == index.end() ? -1 : it->second;
    }
    int ensure(const std::string& n) {
        int id = idOf(n);
        if (id >= 0) return id;
        index[n] = static_cast<int>(names.size());
        names.push_back(n);
        adj.emplace_back();
        return static_cast<int>(names.size()) - 1;
    }
    Edge* findEdge(int u, int v) {
        for (Edge& e : adj[u]) if (e.to == v) return &e;
        return nullptr;
    }
    void setFee(int u, int v, double fee) {
        for (Edge& e : adj[u]) if (e.to == v) e.fee = fee;
        for (Edge& e : adj[v]) if (e.to == u) e.fee = fee;
    }
    double feeOf(int u, int v) const {
        for (const Edge& e : adj[u]) if (e.to == v) return e.fee;
        return 0.0;
    }
    Route build(const std::vector<int>& prev, int s, int t) const {
        Route r;
        std::vector<int> nodes;
        for (int x = t; x != -1; x = prev[x]) nodes.push_back(x);
        std::reverse(nodes.begin(), nodes.end());
        if (nodes.front() != s) return r;
        for (std::size_t i = 0; i < nodes.size(); i++) {
            r.path.push_back(names[nodes[i]]);
            if (i > 0) r.totalFee += feeOf(nodes[i - 1], nodes[i]);
        }
        r.found = true;
        r.hops = static_cast<int>(nodes.size()) - 1;
        return r;
    }
};
