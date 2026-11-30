#include <algorithm>
#include <chrono>
#include <functional>
#include <numeric>
#include <random>
#include <vector>

#include "methods/methods.h"

namespace
{

    // --- Move List Engine (from move_list.cpp) ---

    struct Move
    {
        int delta, type, a, b, c, d;
        bool operator>(const Move &o) const { return delta > o.delta; }
    };

    struct Tour
    {
        Solution sol;
        std::vector<int> pos; // -1 if the node is not selected
        int k;

        int next(int v) const { return sol[(pos[v] + 1) % k]; }
        int prev(int v) const { return sol[(pos[v] + k - 1) % k]; }
        bool edge(int u, int v) const { return pos[u] >= 0 && pos[v] >= 0 && (next(u) == v || prev(u) == v); }

        void reverse(int i, int j)
        {
            int len = (j - i + k) % k + 1;
            for (int t = 0; t < len / 2; t++)
            {
                int x = (i + t) % k, y = (j - t + k) % k;
                std::swap(sol[x], sol[y]);
                pos[sol[x]] = x;
                pos[sol[y]] = y;
            }
        }
    };

    class MoveList
    {
        const Instance &inst;
        Tour &t;
        std::vector<Move> sorted, heap, later;
        size_t cur = 0;
        bool bulk = false;

        void push(const Move &m)
        {
            if (bulk)
            {
                sorted.push_back(m);
                return;
            }
            heap.push_back(m);
            std::push_heap(heap.begin(), heap.end(), std::greater<Move>());
        }

        bool pop(Move &m)
        {
            bool from_heap = !heap.empty() && (cur == sorted.size() || sorted[cur] > heap.front());
            if (from_heap)
            {
                std::pop_heap(heap.begin(), heap.end(), std::greater<Move>());
                m = heap.back();
                heap.pop_back();
            }
            else if (cur < sorted.size())
            {
                m = sorted[cur++];
            }
            else
            {
                return false;
            }
            return true;
        }

    public:
        MoveList(const Instance &inst, Tour &t) : inst(inst), t(t) {}

        void add_2opt(int a, int b, int c, int d)
        {
            if (a == c || a == d || b == c || b == d)
                return;
            auto &D = inst.dist;
            int delta = D[a][c] + D[b][d] - D[a][b] - D[c][d];
            if (delta >= 0)
                return;
            push({delta, 0, a, b, c, d});
        }

        void add_exchange(int v, int u)
        {
            int p = t.prev(v), s = t.next(v);
            auto &D = inst.dist;
            int delta = D[p][u] + D[u][s] - D[p][v] - D[v][s] + inst.cost[u] - inst.cost[v];
            if (delta < 0)
                push({delta, 1, p, v, s, u});
        }

        void edge_moves(int a, int b)
        {
            const std::vector<int> &Da = inst.dist[a], &Db = inst.dist[b];
            int ab = Da[b];
            for (int i = 0; i < t.k; i++)
            {
                int c = t.sol[i], d = t.sol[i + 1 < t.k ? i + 1 : 0];
                if (c == a || c == b || d == a || d == b)
                    continue;
                int cd = inst.dist[c][d];
                int d1 = Da[c] + Db[d] - ab - cd, d2 = Da[d] + Db[c] - ab - cd;
                if (d1 < 0)
                    push({d1, 0, a, b, c, d});
                if (d2 < 0)
                    push({d2, 0, a, b, d, c});
            }
        }

        void node_moves(int v)
        {
            int p = t.prev(v), s = t.next(v);
            auto &D = inst.dist;
            int base = -D[p][v] - D[v][s] - inst.cost[v];
            for (int u = 0; u < inst.n; u++)
            {
                if (t.pos[u] >= 0)
                    continue;
                int delta = base + D[p][u] + D[u][s] + inst.cost[u];
                if (delta < 0)
                    push({delta, 1, p, v, s, u});
            }
        }

        void all_moves()
        {
            sorted.erase(sorted.begin(), sorted.begin() + cur);
            sorted.insert(sorted.end(), heap.begin(), heap.end());
            heap.clear();
            cur = 0;
            bulk = true;
            for (int i = 0; i < t.k; i++)
                for (int j = i + 2; j < t.k; j++)
                {
                    int a = t.sol[i], b = t.sol[i + 1], c = t.sol[j], d = t.sol[(j + 1) % t.k];
                    add_2opt(a, b, c, d);
                    add_2opt(a, b, d, c);
                }
            for (int v : t.sol)
                node_moves(v);
            bulk = false;
            std::sort(sorted.begin(), sorted.end(), [](const Move &x, const Move &y)
                      { return x.delta < y.delta; });
        }

        int check(const Move &m) const
        {
            if (m.type == 1)
            {
                if (t.pos[m.d] >= 0 || !t.edge(m.a, m.b) || !t.edge(m.b, m.c))
                    return 0;
                return 1;
            }
            if (!t.edge(m.a, m.b) || !t.edge(m.c, m.d))
                return 0;
            bool fa = t.next(m.a) == m.b, fc = t.next(m.c) == m.d;
            return fa == fc ? 1 : 2;
        }

        void apply(const Move &m)
        {
            if (m.type == 1)
            {
                int v = m.b, u = m.d;
                t.sol[t.pos[v]] = u;
                t.pos[u] = t.pos[v];
                t.pos[v] = -1;
                int p = t.prev(u), s = t.next(u);
                edge_moves(p, u);
                edge_moves(u, s);
                for (int x : {p, u, s})
                    node_moves(x);
                for (int w : t.sol)
                    add_exchange(w, v);
                return;
            }
            int a = m.a, b = m.b, c = m.c, d = m.d;
            if (t.next(a) != b)
            {
                std::swap(a, b);
                std::swap(c, d);
            }
            int i = t.pos[b], j = t.pos[c];
            if ((j - i + t.k) % t.k < t.k / 2)
                t.reverse(i, j);
            else
                t.reverse(t.pos[d], t.pos[a]);
            if (t.next(a) == c)
                edge_moves(a, c);
            else
                edge_moves(c, a);
            if (t.next(b) == d)
                edge_moves(b, d);
            else
                edge_moves(d, b);
            for (int x : {a, b, c, d})
                node_moves(x);
        }

        bool step(int &obj)
        {
            bool found = false;
            Move m;
            while (pop(m))
            {
                int r = check(m);
                if (r == 2)
                {
                    later.push_back(m);
                }
                else if (r == 1)
                {
                    apply(m);
                    obj += m.delta;
                    found = true;
                    break;
                }
            }
            for (const Move &m : later)
                push(m);
            later.clear();
            return found;
        }
    };

    // Runs steepest local search with move list starting from an existing solution.
    void steepest_edges_lm_inplace(const Instance &inst, Result &res)
    {
        Tour t{res.sol, std::vector<int>(inst.n, -1), (int)res.sol.size()};
        for (int i = 0; i < t.k; i++)
            t.pos[t.sol[i]] = i;

        MoveList lm(inst, t);
        lm.all_moves();
        while (true)
        {
            if (lm.step(res.obj))
                continue;
            lm.all_moves();
            if (!lm.step(res.obj))
                break;
        }
        res.sol = std::move(t.sol);
    }

    // --- MSLS & ILS Helpers ---

    Result random_with_rng(const Instance &inst, std::mt19937 &rng)
    {
        std::vector<int> perm(inst.n);
        std::iota(perm.begin(), perm.end(), 0);
        std::shuffle(perm.begin(), perm.end(), rng);
        perm.resize(inst.select_count());
        return {perm, objective(inst, perm)};
    }

    // Hybrid Perturbation:
    // 1) Double-bridge (4-opt) move to disrupt tour topology without trivial 2-opt reversal.
    // 2) Random replacement of `num_node_swaps` vertices to alter the selected subset.
    Result perturb(const Instance &inst, const Result &base, std::mt19937 &rng, int num_node_swaps = 3)
    {
        Solution sol = base.sol;
        int k = (int)sol.size();
        int n = inst.n;

        // Step 1: Double-bridge move (4-opt)
        if (k >= 8)
        {
            std::vector<int> cuts(k);
            std::iota(cuts.begin(), cuts.end(), 0);
            std::shuffle(cuts.begin(), cuts.end(), rng);
            cuts.resize(4);
            std::sort(cuts.begin(), cuts.end());
            int a = cuts[0], b = cuts[1], c = cuts[2], d = cuts[3];

            // Reconnect segments A=[0..a], B=[a+1..b], C=[b+1..c], D=[c+1..d], E=[d+1..k-1]
            // in non-sequential order: A + D + C + B + E
            Solution next_sol;
            next_sol.reserve(k);
            next_sol.insert(next_sol.end(), sol.begin(), sol.begin() + a + 1);
            next_sol.insert(next_sol.end(), sol.begin() + c + 1, sol.begin() + d + 1);
            next_sol.insert(next_sol.end(), sol.begin() + b + 1, sol.begin() + c + 1);
            next_sol.insert(next_sol.end(), sol.begin() + a + 1, sol.begin() + b + 1);
            next_sol.insert(next_sol.end(), sol.begin() + d + 1, sol.end());
            sol = std::move(next_sol);
        }

        // Step 2: Inter-route node replacements
        std::vector<char> used(n, 0);
        for (int v : sol)
            used[v] = 1;

        std::vector<int> unselected;
        unselected.reserve(n - k);
        for (int v = 0; v < n; v++)
        {
            if (!used[v])
                unselected.push_back(v);
        }

        int swaps = std::min({num_node_swaps, k, (int)unselected.size()});
        if (swaps > 0)
        {
            std::vector<int> pos(k);
            std::iota(pos.begin(), pos.end(), 0);
            std::shuffle(pos.begin(), pos.end(), rng);
            std::shuffle(unselected.begin(), unselected.end(), rng);

            for (int i = 0; i < swaps; i++)
            {
                sol[pos[i]] = unselected[i];
            }
        }

        return {sol, objective(inst, sol)};
    }

} // namespace

Result msls(const Instance &inst, int start)
{
    constexpr int ITERATIONS = 400;
    std::mt19937 rng(10007 * (start + 1));

    Result best;
    for (int it = 0; it < ITERATIONS; it++)
    {
        Result cur = random_with_rng(inst, rng);
        steepest_edges_lm_inplace(inst, cur);
        if (it == 0 || cur.obj < best.obj)
        {
            best = std::move(cur);
        }
    }
    return best;
}

IlsResult ils_with_stats(const Instance &inst, int start, double time_limit_ms)
{
    auto t_start = std::chrono::steady_clock::now();
    std::mt19937 rng(20011 * (start + 1));

    // Initial random solution + local search with move list
    Result current = random_solution(inst, start);
    steepest_edges_lm_inplace(inst, current);
    int ls_runs = 1;

    while (true)
    {
        auto now = std::chrono::steady_clock::now();
        double elapsed_ms = std::chrono::duration<double, std::milli>(now - t_start).count();
        if (elapsed_ms >= time_limit_ms)
            break;

        Result candidate = perturb(inst, current, rng, 3);
        steepest_edges_lm_inplace(inst, candidate);
        ls_runs++;

        if (candidate.obj < current.obj)
        {
            current = std::move(candidate);
        }
    }

    return {current, ls_runs};
}