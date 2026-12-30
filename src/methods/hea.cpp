#include <algorithm>
#include <chrono>
#include <limits>
#include <numeric>
#include <random>
#include <vector>

#include "methods/methods.h"

namespace
{

    // --- Repair heuristic for Operator 2 (weighted 2-regret cycle insertion) ---

    void repair_greedy_cycle_weighted(const Instance &inst, Solution &sol, double w = 0.5)
    {
        int n = inst.n;
        int target_k = inst.select_count();
        const auto &D = inst.dist;

        std::vector<char> used(n, 0);
        for (int v : sol)
            used[v] = 1;

        // Handle edge case where fewer than 2 nodes remain in common
        while ((int)sol.size() < 2 && (int)sol.size() < target_k)
        {
            int best_u = -1;
            int best_cost = std::numeric_limits<int>::max();
            for (int u = 0; u < n; u++)
            {
                if (!used[u] && inst.cost[u] < best_cost)
                {
                    best_cost = inst.cost[u];
                    best_u = u;
                }
            }
            used[best_u] = 1;
            sol.push_back(best_u);
        }

        while ((int)sol.size() < target_k)
        {
            int m = (int)sol.size();
            int best_u = -1;
            int best_pos = -1;
            double best_score = -std::numeric_limits<double>::infinity();

            for (int u = 0; u < n; u++)
            {
                if (used[u])
                    continue;

                int min1 = std::numeric_limits<int>::max();
                int min2 = std::numeric_limits<int>::max();
                int pos1 = 0;

                for (int i = 0; i < m; i++)
                {
                    int a = sol[i];
                    int b = sol[(i + 1) % m];
                    int delta = D[a][u] + D[u][b] - D[a][b] + inst.cost[u];
                    if (delta < min1)
                    {
                        min2 = min1;
                        min1 = delta;
                        pos1 = i + 1;
                    }
                    else if (delta < min2)
                    {
                        min2 = delta;
                    }
                }

                double regret = (min2 == std::numeric_limits<int>::max()) ? 0.0 : (double)(min2 - min1);
                // Higher score is better: w * regret - (1 - w) * min1
                double score = w * regret - (1.0 - w) * (double)min1;
                if (score > best_score)
                {
                    best_score = score;
                    best_u = u;
                    best_pos = pos1;
                }
            }

            used[best_u] = 1;
            sol.insert(sol.begin() + best_pos, best_u);
        }
    }

    // --- Recombination Operator 1: Common nodes & edges as subpaths + random fill ---

    Result recombine_op1(const Instance &inst, const Solution &p1, const Solution &p2, std::mt19937 &rng)
    {
        int n = inst.n;
        int k = inst.select_count();

        std::vector<int> pos2(n, -1);
        for (int i = 0; i < k; i++)
            pos2[p2[i]] = i;

        std::vector<std::vector<int>> adj(n);
        std::vector<char> in_common(n, 0);
        std::vector<char> used_in_child(n, 0);
        int common_count = 0;

        for (int i = 0; i < k; i++)
        {
            int u = p1[i];
            if (pos2[u] >= 0)
            {
                in_common[u] = 1;
                used_in_child[u] = 1;
                common_count++;
            }
            int v = p1[(i + 1) % k];
            if (pos2[u] >= 0 && pos2[v] >= 0)
            {
                int pu = pos2[u];
                int prev_u = p2[(pu + k - 1) % k];
                int next_u = p2[(pu + 1) % k];
                if (v == prev_u || v == next_u)
                {
                    adj[u].push_back(v);
                    adj[v].push_back(u);
                }
            }
        }

        std::vector<std::vector<int>> subpaths;
        std::vector<char> visited(n, 0);

        // Start from endpoints (degree <= 1)
        for (int u = 0; u < n; u++)
        {
            if (!in_common[u] || visited[u])
                continue;
            if (adj[u].size() <= 1)
            {
                std::vector<int> path;
                int cur = u;
                int prev = -1;
                while (cur != -1)
                {
                    visited[cur] = 1;
                    path.push_back(cur);
                    int nxt = -1;
                    for (int nb : adj[cur])
                    {
                        if (nb != prev && !visited[nb])
                        {
                            nxt = nb;
                            break;
                        }
                    }
                    prev = cur;
                    cur = nxt;
                }
                subpaths.push_back(std::move(path));
            }
        }

        // Handle the case where p1 and p2 are identical cycles (all degrees == 2)
        for (int u = 0; u < n; u++)
        {
            if (in_common[u] && !visited[u])
            {
                std::vector<int> path;
                int cur = u;
                int prev = -1;
                while (cur != -1)
                {
                    visited[cur] = 1;
                    path.push_back(cur);
                    int nxt = -1;
                    for (int nb : adj[cur])
                    {
                        if (nb != prev && !visited[nb])
                        {
                            nxt = nb;
                            break;
                        }
                    }
                    prev = cur;
                    cur = nxt;
                }
                subpaths.push_back(std::move(path));
            }
        }

        // Add random unselected nodes as single-node subpaths to reach k nodes
        int needed = k - common_count;
        if (needed > 0)
        {
            std::vector<int> candidates;
            candidates.reserve(n - common_count);
            for (int u = 0; u < n; u++)
            {
                if (!used_in_child[u])
                    candidates.push_back(u);
            }
            std::shuffle(candidates.begin(), candidates.end(), rng);
            for (int i = 0; i < needed; i++)
            {
                subpaths.push_back({candidates[i]});
            }
        }

        // Shuffle subpaths and randomly reverse each subpath's orientation
        std::shuffle(subpaths.begin(), subpaths.end(), rng);
        std::uniform_int_distribution<int> flip(0, 1);

        Solution child;
        child.reserve(k);
        for (auto &sp : subpaths)
        {
            if (sp.size() > 1 && flip(rng) == 1)
                std::reverse(sp.begin(), sp.end());
            for (int v : sp)
                child.push_back(v);
        }

        return {child, objective(inst, child)};
    }

    // --- Recombination Operator 2: Filter parent 1 by parent 2 + greedy repair ---

    Result recombine_op2(const Instance &inst, const Solution &p1, const Solution &p2, std::mt19937 &rng)
    {
        int n = inst.n;
        std::uniform_int_distribution<int> coin(0, 1);
        const Solution &base = coin(rng) ? p1 : p2;
        const Solution &other = (&base == &p1) ? p2 : p1;

        std::vector<char> in_other(n, 0);
        for (int v : other)
            in_other[v] = 1;

        Solution child;
        child.reserve(inst.select_count());
        for (int v : base)
        {
            if (in_other[v])
                child.push_back(v);
        }

        repair_greedy_cycle_weighted(inst, child, 0.5);
        return {child, objective(inst, child)};
    }

    bool contains_objective(const std::vector<Result> &pop, int obj)
    {
        for (const auto &ind : pop)
        {
            if (ind.obj == obj)
                return true;
        }
        return false;
    }

} // namespace

HeaResult hea(const Instance &inst, int start, RecombineOp op, bool use_ls, double time_limit_ms)
{
    constexpr int POP_SIZE = 20;
    auto t_start = std::chrono::steady_clock::now();
    std::mt19937 rng(30011 * (start + 1));

    // 1. Initialize elite population of 20 unique local optima
    std::vector<Result> pop;
    pop.reserve(POP_SIZE);
    int seed = start * 1000;
    while ((int)pop.size() < POP_SIZE)
    {
        Result ind = random_solution(inst, seed++);
        steepest_edges_lm_inplace(inst, ind);
        if (!contains_objective(pop, ind.obj))
        {
            pop.push_back(std::move(ind));
        }
    }

    std::uniform_int_distribution<int> pick(0, POP_SIZE - 1);
    int iterations = 0;

    // 2. Steady-state evolutionary loop
    while (true)
    {
        auto now = std::chrono::steady_clock::now();
        double elapsed_ms = std::chrono::duration<double, std::milli>(now - t_start).count();
        if (elapsed_ms >= time_limit_ms)
            break;

        int i1 = pick(rng);
        int i2 = pick(rng);
        while (i2 == i1)
            i2 = pick(rng);

        Result child = (op == RecombineOp::CommonSubpaths)
                           ? recombine_op1(inst, pop[i1].sol, pop[i2].sol, rng)
                           : recombine_op2(inst, pop[i1].sol, pop[i2].sol, rng);

        if (use_ls)
        {
            steepest_edges_lm_inplace(inst, child);
        }
        iterations++;

        int worst_idx = 0;
        for (int i = 1; i < POP_SIZE; i++)
        {
            if (pop[i].obj > pop[worst_idx].obj)
                worst_idx = i;
        }

        if (child.obj < pop[worst_idx].obj && !contains_objective(pop, child.obj))
        {
            pop[worst_idx] = std::move(child);
        }
    }

    int best_idx = 0;
    for (int i = 1; i < POP_SIZE; i++)
    {
        if (pop[i].obj < pop[best_idx].obj)
            best_idx = i;
    }

    return {pop[best_idx], iterations};
}