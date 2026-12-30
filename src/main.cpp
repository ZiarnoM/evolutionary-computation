#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

#include "core/instance.h"
#include "core/solution.h"
#include "methods/methods.h"

namespace fs = std::filesystem;

static std::vector<Method> methods_for(int assignment)
{
    std::vector<Method> methods = {{"random", random_solution},
                                   {"nn_end", nn_end},
                                   {"nn_any", nn_any},
                                   {"greedy_cycle", greedy_cycle}};
    if (assignment == 1)
        return methods;
    if (assignment == 2)
    {
        methods.push_back({"nn_any_regret", nn_any_regret});
        methods.push_back({"nn_any_weighted", nn_any_weighted});
        methods.push_back({"greedy_cycle_regret", greedy_cycle_regret});
        methods.push_back({"greedy_cycle_weighted", greedy_cycle_weighted});
        return methods;
    }
    if (assignment == 3)
    {
        methods.push_back({"steepest_nodes_random", steepest_nodes_random});
        methods.push_back({"steepest_nodes_greedy", steepest_nodes_greedy});
        methods.push_back({"steepest_edges_random", steepest_edges_random});
        methods.push_back({"steepest_edges_greedy", steepest_edges_greedy});

        methods.push_back({"greedy_nodes_random", greedy_nodes_random});
        methods.push_back({"greedy_nodes_greedy", greedy_nodes_greedy});
        methods.push_back({"greedy_edges_random", greedy_edges_random});
        methods.push_back({"greedy_edges_greedy", greedy_edges_greedy});

        return methods;
    }
    if (assignment == 4)
    {
        methods.push_back({"steepest_edges_10candidate", steepest_edges_random_10candidate});
        return methods;
    }
    if (assignment == 5)
    {
        methods.push_back({"steepest_edges_random", steepest_edges_random});
        methods.push_back({"steepest_edges_10candidate", steepest_edges_random_10candidate});
        methods.push_back({"steepest_edges_lm", steepest_edges_lm});
        return methods;
    }
    // for time comparision
    if (assignment == 6)
    {
        methods.push_back({"steepest_edges_random", steepest_edges_random});
        methods.push_back({"steepest_edges_10candidate", steepest_edges_random_10candidate});
        methods.push_back({"steepest_edges_lm", steepest_edges_lm});
        return methods;
    }
    // MSLS, ILS and LNS are added in main, they need the time limit
    if (assignment == 7)
        return {{"greedy_cycle_weighted", greedy_cycle_weighted},
                {"nn_any_weighted", nn_any_weighted},
                {"steepest_edges_lm", steepest_edges_lm}};

    return {};
}

// Reads a solution saved as one node index per line.
static Solution load_solution(const std::string &path)
{
    std::ifstream in(path);
    if (!in)
        throw std::runtime_error("cannot open solution file: " + path);
    Solution sol;
    int v;
    while (in >> v)
        sol.push_back(v);
    return sol;
}

static int common_nodes(const std::vector<char> &in_a, const Solution &b)
{
    int cnt = 0;
    for (int v : b)
        if (in_a[v])
            cnt++;
    return cnt;
}

// Counts common undirected edges between two cycles of length k.
static int common_edges(const Solution &a, const Solution &b, const std::vector<int> &pos_a)
{
    int k = (int)a.size();
    int cnt = 0;
    for (int i = 0; i < k; i++)
    {
        int u = b[i];
        int v = b[(i + 1) % k];
        int pu = pos_a[u];
        if (pu < 0)
            continue;
        int prev_u = a[(pu + k - 1) % k];
        int next_u = a[(pu + 1) % k];
        if (v == prev_u || v == next_u)
            cnt++;
    }
    return cnt;
}

struct Stats
{
    Result best;
    int best_start = -1, worst = 0;
    double avg = 0, total_ms = 0, worst_ms = 0, best_ms = std::numeric_limits<double>::infinity();
    std::vector<int> objs;
};

// Runs the method for starts 0..runs-1 and checks each solution. Exits on an invalid one.
static Stats run_all(const Instance &inst, const Method &m, int runs)
{
    Stats st;
    long long sum = 0;
    for (int s = 0; s < runs; s++)
    {
        auto t0 = std::chrono::steady_clock::now();
        Result r = m.run(inst, s);
        auto t1 = std::chrono::steady_clock::now();
        double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        st.total_ms += ms;
        st.worst_ms = std::max(st.worst_ms, ms);
        st.best_ms = std::min(st.best_ms, ms);

        std::string err = validate(inst, r.sol);
        if (err.empty() && r.obj != objective(inst, r.sol))
            err = "objective mismatch: method says " + std::to_string(r.obj) +
                  ", recomputed " + std::to_string(objective(inst, r.sol));
        if (!err.empty())
        {
            std::cerr << inst.name << " " << m.name << " start " << s << ": " << err << "\n";
            std::exit(1);
        }

        st.objs.push_back(r.obj);
        if (st.best_start < 0 || r.obj < st.best.obj)
        {
            st.best = r;
            st.best_start = s;
        }
        st.worst = std::max(st.worst, r.obj);
        sum += r.obj;
    }
    st.avg = (double)sum / runs;
    return st;
}

int main(int argc, char **argv)
{
    int assignment = 1;
    for (int i = 1; i < argc; i++)
    {
        std::string arg = argv[i];
        if (arg == "--assignment" && i + 1 < argc)
        {
            assignment = std::stoi(argv[++i]);
        }
        else
        {
            std::cerr << "usage: " << argv[0] << " [--assignment N]\n";
            return 1;
        }
    }

    std::vector<Method> methods = methods_for(assignment);
    if (methods.empty() && assignment != 8 && assignment != 9)
    {
        std::cerr << "unknown assignment " << assignment << "\n";
        return 1;
    }

    std::string root = PROJECT_DIR;
    fs::path out = fs::path(root) / "results" / ("assignment" + std::to_string(assignment));
    fs::create_directories(out / "best");

    std::ofstream summary(out / "summary.csv");
    std::ofstream runs(out / "runs.csv");
    summary << std::fixed << std::setprecision(4);
    summary << "instance,method,min,max,avg,best_start,total_ms,min_ms,max_ms,avg_ms\n";
    runs << "instance,method,start,objective\n";

    std::printf("%-5s %-22s %8s %8s %10s %10s\n", "inst", "method", "min", "max", "avg",
                "ms/run");
    // runs the method, saves the results and returns the average time in ms
    auto run_and_save = [&](const Instance &inst, const Method &m, int count)
    {
        const std::string &name = inst.name;
        Stats st = run_all(inst, m, count);
        for (int s = 0; s < count; s++)
            runs << name << "," << m.name << "," << s << "," << st.objs[s] << "\n";
        summary << name << "," << m.name << "," << st.best.obj << "," << st.worst << ","
                << st.avg << "," << st.best_start << "," << st.total_ms << ","
                << st.best_ms << "," << st.worst_ms << "," << st.total_ms / count << "\n";
        std::ofstream f(out / "best" / (name + "_" + m.name + ".txt"));
        for (int v : st.best.sol)
            f << v << "\n";

        std::printf("%-5s %-22s %8d %8d %10.1f %10.4f\n", name.c_str(), m.name.c_str(),
                    st.best.obj, st.worst, st.avg, st.total_ms / count);
        return st.total_ms / count;
    };
    if (!methods.empty())
    {
        for (std::string name : {"TSPA", "TSPB"})
        {
            Instance inst = load_instance(root + "/data/" + name + ".csv");
            for (const Method &m : methods)
                run_and_save(inst, m, inst.n);
        }
    }

    // weight of the regret in the weighted criterion, 0 is plain greedy, 1 is pure regret
    if (assignment == 2)
    {
        std::ofstream weights(out / "weights.csv");
        weights << std::fixed << std::setprecision(4);
        weights << "instance,base,w,min,max,avg\n";
        for (std::string name : {"TSPA", "TSPB"})
        {
            Instance inst = load_instance(root + "/data/" + name + ".csv");
            for (bool cycle : {false, true})
            {
                std::string base = cycle ? "greedy_cycle" : "nn_any";
                for (int i = 0; i <= 10; i++)
                {
                    double w = i / 10.0;
                    Method m{base, [cycle, w](const Instance &in, int s)
                             {
                                 return regret_insertion(in, s, cycle, w);
                             }};
                    Stats st = run_all(inst, m, inst.n);
                    weights << name << "," << base << "," << w << "," << st.best.obj << ","
                            << st.worst << "," << st.avg << "\n";
                }
            }
        }
    }
    if (assignment == 4)
    {
        std::ofstream weights(out / "candidates.csv");
        weights << std::fixed << std::setprecision(4);
        weights << "instance,base,candidate_count,min,max,avg,min_ms,max_ms,avg_ms\n";
        for (std::string name : {"TSPA", "TSPB"})
        {
            Instance inst = load_instance(root + "/data/" + name + ".csv");
            for (int candidate_count : {4, 6, 8, 10, 12, 14, 16, 18, 20})
            {
                Method m{"steepest_edges_random_candidate", [candidate_count](const Instance &in, int s)
                         {
                             return steepest_edges_random_candidate(in, s, candidate_count);
                         }};
                Stats st = run_all(inst, m, inst.n);
                weights << name << "," << "steepest_edges_random_candidate" << "," << candidate_count
                        << "," << st.best.obj << "," << st.worst << "," << st.avg << "," << st.best_ms << "," << st.worst_ms << "," << st.total_ms / inst.n << "\n";
            }
        }
    }
    if (assignment == 6)
    {
        constexpr int RUNS = 20;
        std::ofstream ils_stats_csv(out / "ils_ls_runs.csv");
        ils_stats_csv << std::fixed << std::setprecision(4);
        ils_stats_csv << "instance,run,objective,ms,ls_runs\n";

        for (std::string name : {"TSPA", "TSPB"})
        {
            Instance inst = load_instance(root + "/data/" + name + ".csv");

            // 1. Run MSLS 20 times and measure average runtime
            Stats msls_st;
            long long msls_sum = 0;
            for (int r_idx = 0; r_idx < RUNS; r_idx++)
            {
                auto t0 = std::chrono::steady_clock::now();
                Result r = msls(inst, r_idx);
                auto t1 = std::chrono::steady_clock::now();
                double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

                std::string err = validate(inst, r.sol);
                if (err.empty() && r.obj != objective(inst, r.sol))
                    err = "objective mismatch";
                if (!err.empty())
                {
                    std::cerr << inst.name << " msls run " << r_idx << ": " << err << "\n";
                    std::exit(1);
                }

                msls_st.total_ms += ms;
                msls_st.best_ms = std::min(msls_st.best_ms, ms);
                msls_st.worst_ms = std::max(msls_st.worst_ms, ms);
                msls_st.objs.push_back(r.obj);
                if (msls_st.best_start < 0 || r.obj < msls_st.best.obj)
                {
                    msls_st.best = r;
                    msls_st.best_start = r_idx;
                }
                msls_st.worst = std::max(msls_st.worst, r.obj);
                msls_sum += r.obj;
                runs << name << ",msls," << r_idx << "," << r.obj << "\n";
            }
            msls_st.avg = (double)msls_sum / RUNS;
            double avg_msls_ms = msls_st.total_ms / RUNS;

            summary << name << ",msls," << msls_st.best.obj << "," << msls_st.worst << ","
                    << msls_st.avg << "," << msls_st.best_start << "," << msls_st.total_ms << ","
                    << msls_st.best_ms << "," << msls_st.worst_ms << "," << avg_msls_ms << "\n";
            {
                std::ofstream f(out / "best" / (name + "_msls.txt"));
                for (int v : msls_st.best.sol)
                    f << v << "\n";
            }
            std::printf("%-5s %-22s %8d %8d %10.1f %10.4f\n", name.c_str(), "msls",
                        msls_st.best.obj, msls_st.worst, msls_st.avg, avg_msls_ms);

            // 2. Run ILS 20 times with time limit = avg_msls_ms
            Stats ils_st;
            long long ils_sum = 0;
            long long total_ls_runs = 0;
            int min_ls_runs = std::numeric_limits<int>::max();
            int max_ls_runs = 0;

            for (int r_idx = 0; r_idx < RUNS; r_idx++)
            {
                auto t0 = std::chrono::steady_clock::now();
                IlsResult ir = ils_with_stats(inst, r_idx, avg_msls_ms);
                auto t1 = std::chrono::steady_clock::now();
                double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
                Result &r = ir.res;

                std::string err = validate(inst, r.sol);
                if (err.empty() && r.obj != objective(inst, r.sol))
                    err = "objective mismatch";
                if (!err.empty())
                {
                    std::cerr << inst.name << " ils run " << r_idx << ": " << err << "\n";
                    std::exit(1);
                }

                ils_st.total_ms += ms;
                ils_st.best_ms = std::min(ils_st.best_ms, ms);
                ils_st.worst_ms = std::max(ils_st.worst_ms, ms);
                ils_st.objs.push_back(r.obj);
                if (ils_st.best_start < 0 || r.obj < ils_st.best.obj)
                {
                    ils_st.best = r;
                    ils_st.best_start = r_idx;
                }
                ils_st.worst = std::max(ils_st.worst, r.obj);
                ils_sum += r.obj;

                total_ls_runs += ir.ls_runs;
                min_ls_runs = std::min(min_ls_runs, ir.ls_runs);
                max_ls_runs = std::max(max_ls_runs, ir.ls_runs);

                runs << name << ",ils," << r_idx << "," << r.obj << "\n";
                ils_stats_csv << name << "," << r_idx << "," << r.obj << "," << ms << "," << ir.ls_runs << "\n";
            }
            ils_st.avg = (double)ils_sum / RUNS;
            double avg_ils_ms = ils_st.total_ms / RUNS;

            summary << name << ",ils," << ils_st.best.obj << "," << ils_st.worst << ","
                    << ils_st.avg << "," << ils_st.best_start << "," << ils_st.total_ms << ","
                    << ils_st.best_ms << "," << ils_st.worst_ms << "," << avg_ils_ms << "\n";
            {
                std::ofstream f(out / "best" / (name + "_ils.txt"));
                for (int v : ils_st.best.sol)
                    f << v << "\n";
            }
            std::printf("%-5s %-22s %8d %8d %10.1f %10.4f (LS runs: min=%d, max=%d, avg=%.1f)\n",
                        name.c_str(), "ils", ils_st.best.obj, ils_st.worst, ils_st.avg,
                        avg_ils_ms, min_ls_runs, max_ls_runs, (double)total_ls_runs / RUNS);
        }
    }
    if (assignment == 7)
    {
        constexpr int RUNS = 20;
        std::ofstream iters(out / "iterations.csv");
        iters << "instance,method,run,iterations\n";
        const std::vector<std::pair<std::string, Destroy>> destroys = {
            {"nodes", Destroy::Nodes}, {"subpath", Destroy::Subpath}, {"subpaths", Destroy::Subpaths}, {"weighted", Destroy::Weighted}};
        for (std::string name : {"TSPA", "TSPB"})
        {
            Instance inst = load_instance(root + "/data/" + name + ".csv");
            double limit = run_and_save(inst, {"msls", msls}, RUNS);
            run_and_save(inst, {"ils", [&](const Instance &in, int s)
                                {
                                    IlsResult r = ils_with_stats(in, s, limit);
                                    iters << name << ",ils," << s << "," << r.ls_runs - 1 << "\n";
                                    return r.res;
                                }},
                         RUNS);
            for (bool ls : {false, true})
                for (const auto &d : destroys)
                {
                    std::string method = "lns_" + d.first + (ls ? "_ls" : "");
                    run_and_save(inst, {method, [&](const Instance &in, int s)
                                        {
                                            LnsResult r = lns(in, s, d.second, ls, limit);
                                            iters << name << "," << method << "," << s << ","
                                                  << r.iterations << "\n";
                                            return r.res;
                                        }},
                                 RUNS);
                }
        }
    }
    if (assignment == 8)
    {
        constexpr int NUM_OPTIMA = 1000;
        for (std::string name : {"TSPA", "TSPB"})
        {
            Instance inst = load_instance(root + "/data/" + name + ".csv");
            int n = inst.n;
            int k = inst.select_count();

            // 1. Load the best-so-far solution (ILS from Assignment 6)
            fs::path best_path = fs::path(root) / "results" / "assignment6" / "best" / (name + "_ils.txt");
            Solution best_ils = load_solution(best_path.string());
            int best_ils_obj = objective(inst, best_ils);

            // 2. Generate 1000 random local optima using greedy local search
            std::vector<Solution> opts;
            std::vector<int> objs;
            opts.reserve(NUM_OPTIMA);
            objs.reserve(NUM_OPTIMA);

            int best_idx = 0;
            double total_ms = 0;
            double best_ms = std::numeric_limits<double>::infinity();
            double worst_ms = 0;

            for (int s = 0; s < NUM_OPTIMA; s++)
            {
                auto t0 = std::chrono::steady_clock::now();
                Result r = greedy_edges_random(inst, s);
                auto t1 = std::chrono::steady_clock::now();
                double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

                total_ms += ms;
                best_ms = std::min(best_ms, ms);
                worst_ms = std::max(worst_ms, ms);

                std::string err = validate(inst, r.sol);
                if (err.empty() && r.obj != objective(inst, r.sol))
                    err = "objective mismatch";
                if (!err.empty())
                {
                    std::cerr << name << " convexity opt " << s << ": " << err << "\n";
                    std::exit(1);
                }
                if (s > 0 && r.obj < objs[best_idx])
                    best_idx = s;
                opts.push_back(std::move(r.sol));
                objs.push_back(r.obj);
            }

            // Write summary.csv, runs.csv, and best solution for best1000
            long long sum_obj = 0;
            int worst_obj = objs[0];
            for (int i = 0; i < NUM_OPTIMA; i++)
            {
                sum_obj += objs[i];
                worst_obj = std::max(worst_obj, objs[i]);
                runs << name << ",best1000," << i << "," << objs[i] << "\n";
            }
            double avg_obj = (double)sum_obj / NUM_OPTIMA;
            double avg_ms = total_ms / NUM_OPTIMA;

            summary << name << ",best1000," << objs[best_idx] << "," << worst_obj << ","
                    << avg_obj << "," << best_idx << "," << total_ms << ","
                    << best_ms << "," << worst_ms << "," << avg_ms << "\n";

            {
                std::ofstream f(out / "best" / (name + "_best1000.txt"));
                for (int v : opts[best_idx])
                    f << v << "\n";
            }

            // Precompute lookup tables for fast O(k) comparisons
            std::vector<std::vector<char>> in_sol(NUM_OPTIMA, std::vector<char>(n, 0));
            std::vector<std::vector<int>> pos_in_sol(NUM_OPTIMA, std::vector<int>(n, -1));
            for (int i = 0; i < NUM_OPTIMA; i++)
            {
                for (int p = 0; p < k; p++)
                {
                    int v = opts[i][p];
                    in_sol[i][v] = 1;
                    pos_in_sol[i][v] = p;
                }
            }

            std::vector<char> in_ils(n, 0);
            std::vector<int> pos_ils(n, -1);
            for (int p = 0; p < k; p++)
            {
                in_ils[best_ils[p]] = 1;
                pos_ils[best_ils[p]] = p;
            }

            // 3. Compute all pairwise similarities (for average similarity)
            std::vector<long long> sum_nodes(NUM_OPTIMA, 0);
            std::vector<long long> sum_edges(NUM_OPTIMA, 0);
            for (int i = 0; i < NUM_OPTIMA; i++)
            {
                for (int j = i + 1; j < NUM_OPTIMA; j++)
                {
                    int cn = common_nodes(in_sol[i], opts[j]);
                    int ce = common_edges(opts[i], opts[j], pos_in_sol[i]);
                    sum_nodes[i] += cn;
                    sum_nodes[j] += cn;
                    sum_edges[i] += ce;
                    sum_edges[j] += ce;
                }
            }

            // 4. Write convexity CSV
            std::ofstream csv(out / ("convexity_" + name + ".csv"));
            csv << std::fixed << std::setprecision(4);
            csv << "idx,objective,is_best_1000,avg_nodes,avg_edges,"
                   "best1000_nodes,best1000_edges,best_ils_nodes,best_ils_edges\n";

            for (int i = 0; i < NUM_OPTIMA; i++)
            {
                double avg_n = (double)sum_nodes[i] / (NUM_OPTIMA - 1);
                double avg_e = (double)sum_edges[i] / (NUM_OPTIMA - 1);
                int b1000_n = common_nodes(in_sol[best_idx], opts[i]);
                int b1000_e = common_edges(opts[best_idx], opts[i], pos_in_sol[best_idx]);
                int bils_n = common_nodes(in_ils, opts[i]);
                int bils_e = common_edges(best_ils, opts[i], pos_ils);

                csv << i << "," << objs[i] << "," << (i == best_idx ? 1 : 0) << ","
                    << avg_n << "," << avg_e << ","
                    << b1000_n << "," << b1000_e << ","
                    << bils_n << "," << bils_e << "\n";
            }

            std::printf("%-5s %-22s %8d %8d %10.1f %10.4f (best_ils=%d)\n",
                        name.c_str(), "best1000", objs[best_idx], worst_obj,
                        avg_obj, avg_ms, best_ils_obj);
        }
    }
    if (assignment == 9)
    {
        constexpr int RUNS = 20;
        std::ofstream iters(out / "iterations.csv");
        iters << "instance,method,run,iterations\n";

        for (std::string name : {"TSPA", "TSPB"})
        {
            Instance inst = load_instance(root + "/data/" + name + ".csv");

            // Use the average runtime of MSLS as the time limit (same as ILS/LNS)
            double limit = run_and_save(inst, {"msls", msls}, RUNS);

            run_and_save(inst, {"ils", [&](const Instance &in, int s)
                                {
                                    IlsResult r = ils_with_stats(in, s, limit);
                                    iters << name << ",ils," << s << "," << r.ls_runs - 1 << "\n";
                                    return r.res;
                                }},
                         RUNS);

            // HEA variants: Operator 1 (with LS), Operator 2 (with LS), Operator 2 (without LS)
            struct HeaCfg
            {
                std::string name;
                RecombineOp op;
                bool use_ls;
            };
            const std::vector<HeaCfg> configs = {
                {"hea_op1_ls", RecombineOp::CommonSubpaths, true},
                {"hea_op2_ls", RecombineOp::ParentRepair, true},
                {"hea_op2_no_ls", RecombineOp::ParentRepair, false},
            };

            for (const auto &cfg : configs)
            {
                run_and_save(inst, {cfg.name, [&](const Instance &in, int s)
                                    {
                                        HeaResult r = hea(in, s, cfg.op, cfg.use_ls, limit);
                                        iters << name << "," << cfg.name << "," << s << ","
                                              << r.iterations << "\n";
                                        return r.res;
                                    }},
                             RUNS);
            }
        }
    }
    std::printf("results written to %s\n", out.c_str());
    return 0;
}