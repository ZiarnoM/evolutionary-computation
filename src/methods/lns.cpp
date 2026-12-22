#include <algorithm>
#include <chrono>
#include <limits>
#include <numeric>
#include <random>
#include <vector>

#include "methods/methods.h"

namespace {

const int INF = std::numeric_limits<int>::max();

int random_int(int lo, int hi, std::mt19937& rng) {
    return std::uniform_int_distribution<int>(lo, hi)(rng);
}

// All destroy operators only mark positions of the solution to remove, r in total.

std::vector<char> random_nodes(int k, int r, std::mt19937& rng) {
    std::vector<char> removed(k, 0);
    std::fill(removed.begin(), removed.begin() + r, 1);
    std::shuffle(removed.begin(), removed.end(), rng);
    return removed;
}

// m separate subpaths with (almost) equal lengths, at least one node stays between them
std::vector<char> random_subpaths(int k, int r, int m, std::mt19937& rng) {
    // k - r remaining nodes are cut into m random non-empty parts
    std::vector<int> cuts(k - r - 1);
    std::iota(cuts.begin(), cuts.end(), 1);
    std::shuffle(cuts.begin(), cuts.end(), rng);
    cuts.resize(m - 1);
    cuts.push_back(0);
    cuts.push_back(k - r);
    std::sort(cuts.begin(), cuts.end());

    std::vector<char> removed(k, 0);
    int pos = random_int(0, k - 1, rng);
    for (int i = 0; i < m; i++) {
        int len = r / m + (i < r % m);
        for (int j = 0; j < len; j++)
            removed[(pos + j) % k] = 1;
        pos += len + cuts[i + 1] - cuts[i];
    }
    return removed;
}

// roulette without replacement, weight = cost of the node + lengths of its two edges
std::vector<char> weighted_nodes(const Instance& inst, const Solution& sol, int r,
                                 std::mt19937& rng) {
    int k = sol.size();
    std::vector<int> weight(k);
    for (int i = 0; i < k; i++) {
        int p = sol[(i + k - 1) % k], v = sol[i], s = sol[(i + 1) % k];
        weight[i] = inst.dist[p][v] + inst.dist[v][s] + inst.cost[v];
    }
    int total = std::accumulate(weight.begin(), weight.end(), 0);

    std::vector<char> removed(k, 0);
    for (int t = 0; t < r; t++) {
        int x = random_int(1, total, rng), i = 0;
        while (x > weight[i])
            x -= weight[i++];
        removed[i] = 1;
        total -= weight[i];
        weight[i] = 0;
    }
    return removed;
}

// two cheapest insertions of an unselected node, an edge is given by its first node
struct Insertion {
    int d1 = INF, d2 = INF, e1 = -1, e2 = -1;

    void add(int delta, int e) {
        if (delta < d1) {
            d2 = d1;
            e2 = e1;
            d1 = delta;
            e1 = e;
        } else if (delta < d2) {
            d2 = delta;
            e2 = e;
        }
    }
};

}  // namespace

Solution destroy(const Instance& inst, const Solution& sol, Destroy type, std::mt19937& rng) {
    int k = sol.size(), r = k * 3 / 10;
    std::vector<char> removed;
    if (type == Destroy::Nodes)
        removed = random_nodes(k, r, rng);
    else if (type == Destroy::Subpath)
        removed = random_subpaths(k, r, 1, rng);
    else if (type == Destroy::Subpaths)
        removed = random_subpaths(k, r, random_int(3, 5, rng), rng);
    else
        removed = weighted_nodes(inst, sol, r, rng);

    Solution left;
    for (int i = 0; i < k; i++)
        if (!removed[i])
            left.push_back(sol[i]);
    // the repair works on a path, so the cycle is broken at a random edge
    std::rotate(left.begin(), left.begin() + random_int(0, left.size() - 1, rng), left.end());
    return left;
}

Instance add_dummy(const Instance& inst) {
    Instance ext = inst;
    for (auto& row : ext.dist)
        row.push_back(0);
    ext.dist.push_back(std::vector<int>(inst.n + 1, 0));
    ext.cost.push_back(0);
    ext.n++;
    return ext;
}

// Nearest neighbor (any position) with the weighted criterion (as in regret.cpp with
// w = 0.5), started from a partial path. The dummy node (the last one in ext) has distance 0
// to all nodes and joins the ends of the path, so inserting next to it extends the path.
// The two best insertions of every node are kept between the steps and searched again only
// if one of them used the edge that was just removed.
Result repair(const Instance& ext, const Solution& path, int k) {
    const auto& d = ext.dist;
    int dummy = ext.n - 1, m = path.size();
    std::vector<int> next(ext.n, -1);  // -1 if the node is not selected
    next[dummy] = path[0];
    for (int i = 0; i < m; i++)
        next[path[i]] = i + 1 < m ? path[i + 1] : dummy;

    std::vector<Insertion> ins(ext.n);
    auto delta = [&](int j, int a) {
        int b = next[a];
        return d[a][j] + d[j][b] - d[a][b] + ext.cost[j];
    };
    auto search = [&](int j) {
        ins[j] = {};
        int a = dummy;
        do {
            ins[j].add(delta(j, a), a);
            a = next[a];
        } while (a != dummy);
    };
    for (int j = 0; j < dummy; j++)
        if (next[j] < 0)
            search(j);

    for (; m < k; m++) {
        int best = -1, best_score = 0;
        for (int j = 0; j < dummy; j++) {
            if (next[j] >= 0)
                continue;
            // regret - best insertion = (d2 - d1) - d1
            int score = ins[j].d2 - 2 * ins[j].d1;
            if (best < 0 || score > best_score ||
                (score == best_score && ins[j].d1 < ins[best].d1)) {
                best = j;
                best_score = score;
            }
        }
        int a = ins[best].e1;
        next[best] = next[a];
        next[a] = best;
        for (int j = 0; j < dummy; j++) {
            if (next[j] >= 0)
                continue;
            if (ins[j].e1 == a || ins[j].e2 == a) {
                search(j);
            } else {
                ins[j].add(delta(j, a), a);
                ins[j].add(delta(j, best), best);
            }
        }
    }

    Result res;
    for (int v = next[dummy]; v != dummy; v = next[v])
        res.sol.push_back(v);
    res.obj = objective(ext, res.sol);
    return res;
}

LnsResult lns(const Instance& inst, int start, Destroy type, bool local_search,
              double time_limit_ms) {
    auto t0 = std::chrono::steady_clock::now();
    auto elapsed = [&] {
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0)
            .count();
    };
    std::mt19937 rng(30011 * (start + 1));

    Instance ext = add_dummy(inst);
    LnsResult out;
    Result& x = out.res;
    x = random_solution(inst, start);
    steepest_edges_lm_inplace(inst, x);
    while (elapsed() < time_limit_ms) {
        Result y = repair(ext, destroy(inst, x.sol, type, rng), inst.select_count());
        if (local_search)
            steepest_edges_lm_inplace(inst, y);
        out.iterations++;
        if (y.obj < x.obj)
            x = y;
    }
    return out;
}
