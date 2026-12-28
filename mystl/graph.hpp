#ifndef MYSTL_GRAPH_HPP
#define MYSTL_GRAPH_HPP

#include <cstddef>
#include <limits>
#include "vector.hpp"
#include "queue.hpp"

namespace mystl {

// 邻接矩阵图：base 保存原始道路，active 保存当前可通行道路。
// 支持双向道路关闭与恢复，BFS 求最少路段，Dijkstra 求最短距离。
class MatrixGraph {
public:
    static const long long INF = std::numeric_limits<long long>::max() / 4;

    explicit MatrixGraph(std::size_t n = 0)
        : n_(n), base_(n * n, INF), active_(n * n, INF) {}

    std::size_t size() const { return n_; }

    void addUndirectedEdge(std::size_t u, std::size_t v, long long weight) {
        if (!valid(u) || !valid(v) || u == v || weight <= 0) {
            return;
        }
        if (weight < base_[u * n_ + v]) {
            base_[u * n_ + v] = base_[v * n_ + u] = weight;
            active_[u * n_ + v] = active_[v * n_ + u] = weight;
        }
    }

    bool hasEdge(std::size_t u, std::size_t v) const {
        return valid(u) && valid(v) && base_[u * n_ + v] < INF;
    }

    long long edgeWeight(std::size_t u, std::size_t v) const {
        if (!valid(u) || !valid(v)) {
            return INF;
        }
        return active_[u * n_ + v];
    }

    bool closeEdge(std::size_t u, std::size_t v) {
        if (!hasEdge(u, v)) {
            return false;
        }
        active_[u * n_ + v] = active_[v * n_ + u] = INF;
        return true;
    }

    bool openEdge(std::size_t u, std::size_t v) {
        if (!hasEdge(u, v)) {
            return false;
        }
        active_[u * n_ + v] = active_[v * n_ + u] = base_[u * n_ + v];
        return true;
    }

    bool bfs(std::size_t source, std::size_t target,
             vector<std::size_t>& path, std::size_t& hops) const {
        path.clear();
        hops = 0;
        if (!valid(source) || !valid(target)) {
            return false;
        }
        if (source == target) {
            path.push_back(source);
            return true;
        }

        vector<int> previous(n_, -1);
        vector<char> visited(n_, 0);
        queue<std::size_t> q;
        q.push(source);
        visited[source] = 1;
        previous[source] = static_cast<int>(source);

        bool found = false;
        while (!q.empty() && !found) {
            std::size_t u = q.front();
            q.pop();
            for (std::size_t v = 0; v < n_; ++v) {
                if (active_[u * n_ + v] >= INF || visited[v]) {
                    continue;
                }
                visited[v] = 1;
                previous[v] = static_cast<int>(u);
                if (v == target) {
                    found = true;
                    break;
                }
                q.push(v);
            }
        }
        if (!found) {
            return false;
        }

        vector<std::size_t> reverse_path;
        int cur = static_cast<int>(target);
        while (cur != static_cast<int>(source)) {
            reverse_path.push_back(static_cast<std::size_t>(cur));
            cur = previous[cur];
        }
        reverse_path.push_back(source);
        for (std::size_t i = reverse_path.size(); i > 0; --i) {
            path.push_back(reverse_path[i - 1]);
        }
        hops = path.size() - 1;
        return true;
    }

    // 邻接矩阵上的朴素 Dijkstra，时间复杂度 O(n^2)，空间 O(n)。
    bool dijkstra(std::size_t source, std::size_t target,
                  vector<std::size_t>& path, long long& distance) const {
        path.clear();
        distance = INF;
        if (!valid(source) || !valid(target)) {
            return false;
        }
        if (source == target) {
            path.push_back(source);
            distance = 0;
            return true;
        }

        vector<long long> dist(n_, INF);
        vector<int> previous(n_, -1);
        vector<char> used(n_, 0);
        dist[source] = 0;
        previous[source] = static_cast<int>(source);

        for (std::size_t step = 0; step < n_; ++step) {
            std::size_t u = n_;
            long long best = INF;
            for (std::size_t i = 0; i < n_; ++i) {
                if (!used[i] && dist[i] < best) {
                    best = dist[i];
                    u = i;
                }
            }
            if (u == n_) {
                break;
            }
            used[u] = 1;
            if (u == target) {
                break;
            }
            for (std::size_t v = 0; v < n_; ++v) {
                long long w = active_[u * n_ + v];
                if (w >= INF || used[v]) {
                    continue;
                }
                if (dist[u] + w < dist[v]) {
                    dist[v] = dist[u] + w;
                    previous[v] = static_cast<int>(u);
                }
            }
        }

        if (dist[target] >= INF) {
            return false;
        }
        vector<std::size_t> reverse_path;
        int cur = static_cast<int>(target);
        while (cur != static_cast<int>(source)) {
            reverse_path.push_back(static_cast<std::size_t>(cur));
            cur = previous[cur];
        }
        reverse_path.push_back(source);
        for (std::size_t i = reverse_path.size(); i > 0; --i) {
            path.push_back(reverse_path[i - 1]);
        }
        distance = dist[target];
        return true;
    }

    long long pathDistance(const vector<std::size_t>& path) const {
        if (path.empty()) {
            return INF;
        }
        long long total = 0;
        for (std::size_t i = 0; i + 1 < path.size(); ++i) {
            long long w = active_[path[i] * n_ + path[i + 1]];
            if (w >= INF) {
                return INF;
            }
            total += w;
        }
        return total;
    }

private:
    bool valid(std::size_t v) const { return v < n_; }

    std::size_t n_;
    vector<long long> base_;
    vector<long long> active_;
};

} // namespace mystl

#endif
