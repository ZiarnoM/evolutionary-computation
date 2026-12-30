#pragma once

#include <functional>
#include <random>
#include <string>

#include "core/instance.h"
#include "core/solution.h"

// obj is the objective as tracked by the method itself, checked against
// a full recomputation in the experiment.
struct Result
{
    Solution sol;
    int obj = 0;
};

using MethodFn = std::function<Result(const Instance &inst, int start)>;

struct Method
{
    std::string name;
    MethodFn run;
};

Result random_solution(const Instance &inst, int start);
Result nn_end(const Instance &inst, int start);
Result nn_any(const Instance &inst, int start);
Result greedy_cycle(const Instance &inst, int start);

// w = 0 gives the plain greedy choice, w = 1 the pure 2-regret, see regret.cpp
Result regret_insertion(const Instance &inst, int start, bool cycle, double w);
Result nn_any_regret(const Instance &inst, int start);
Result nn_any_weighted(const Instance &inst, int start);
Result greedy_cycle_regret(const Instance &inst, int start);
Result greedy_cycle_weighted(const Instance &inst, int start);

Result steepest_nodes_random(const Instance &inst, int start);
Result steepest_nodes_greedy(const Instance &inst, int start);
Result steepest_edges_random(const Instance &inst, int start);
Result steepest_edges_greedy(const Instance &inst, int start);
Result greedy_nodes_random(const Instance &inst, int start);
Result greedy_nodes_greedy(const Instance &inst, int start);
Result greedy_edges_random(const Instance &inst, int start);
Result greedy_edges_greedy(const Instance &inst, int start);

Result steepest_edges_random_candidate(const Instance &inst, int start, int candidate_count);
Result steepest_edges_random_10candidate(const Instance &inst, int start);
// steepest local search with a list of improving moves, see move_list.cpp
Result steepest_edges_lm(const Instance &inst, int start);
// the same, but improves the given solution, see ils_msls.cpp
void steepest_edges_lm_inplace(const Instance &inst, Result &res);

struct IlsResult
{
    Result res;
    int ls_runs = 0;
};

Result msls(const Instance &inst, int start);
IlsResult ils_with_stats(const Instance &inst, int start, double time_limit_ms);

// large neighborhood search, see lns.cpp
enum class Destroy
{
    Nodes,
    Subpath,
    Subpaths,
    Weighted
};

struct LnsResult
{
    Result res;
    int iterations = 0;
};

Solution destroy(const Instance &inst, const Solution &sol, Destroy type, std::mt19937 &rng);
Instance add_dummy(const Instance &inst);
Result repair(const Instance &ext, const Solution &path, int k);
LnsResult lns(const Instance &inst, int start, Destroy type, bool local_search, double time_limit_ms);

enum class RecombineOp
{
    CommonSubpaths, // Operator 1
    ParentRepair    // Operator 2
};

struct HeaResult
{
    Result res;
    int iterations = 0;
};

HeaResult hea(const Instance &inst, int start, RecombineOp op, bool use_ls, double time_limit_ms);