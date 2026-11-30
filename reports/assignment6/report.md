---
title: |
  Evolutionary Computation\
  Assignment 6: Multiple start local search (MSLS) and iterated local search (ILS)
author: |
  Michał Żarnowski 160277\
  Piotr Szymiec 160322
geometry: margin=2.3cm
fontsize: 11pt
---

# Problem description

We are given a set of nodes, each with x and y coordinates and a cost. The task is to select exactly half of the nodes (rounded up if the number of nodes is odd) and to form a Hamiltonian cycle through the selected nodes. The goal is to minimize the length of the cycle plus the total cost of the selected nodes. Distances are Euclidean, rounded mathematically to integers, computed in the same way as in the solution checker: `(int)(sqrt(dx*dx + dy*dy) + 0.5)`.

Both instances, TSPA and TSPB, have 200 nodes, so every solution contains 100 nodes. The distance matrix is computed right after reading an instance and the coordinates are then discarded, so the optimization methods only see the distance matrix and the node costs.

# Implemented methods

In Assignment 3 the best neighborhood was the exchange of two edges (2-opt) as the intra-route move together with the exchange of a selected and an unselected node as the inter-route move. In assignment 5 the steepest local search with this neighborhood, started from random solutions, was sped up with a list of improving moves (LM).

**Multiple Start Local Search (MSLS)**

MSLS executes 400 independent iterations of steepest descent local search (accelerated with a move list, using 2-opt intra-route edge exchanges and inter-route node replacements), each initialized from a distinct random solution, and returns the best local optimum found.

**Iterated Local Search (ILS)**

ILS starts from a single random solution optimized via the same move-list steepest local search, then iteratively applies a **hybrid perturbation** followed by local search until reaching the average runtime of MSLS. A perturbed and locally optimized candidate replaces the current solution whenever it achieves a strictly better objective value (`candidate.obj < current.obj`).

In the following, `d` is the distance matrix and `c` is the vector of costs. For a 2-opt move that removes the edges `a->b` and `c->d` and adds `a-c` and `b-d` the change of the objective is `d[a][c] + d[b][d] - d[a][b] - d[c][d]`. For replacing a selected node `v` with neighbors `p` and `s` by an unselected node `u` it is `d[p][u] + d[u][s] - d[p][v] - d[v][s] + c[u] - c[v]`.

## Designed perturbation

ILS applies a **hybrid perturbation** before every iteration of local search except the first one:

1. **Double-bridge (4-opt) move**: Cuts the tour at 4 random edges and reconnects the segments in non-sequential order ($A + D + C + B + E$) to disrupt tour topology without being immediately reversed by 2-opt.
2. **Random node swaps**: Replaces 3 randomly selected tour vertices with 3 unselected vertices to explore new node subsets.

Perturbation pseudocode:

```
Perturb(solution, n, num_swaps = 3)
    k ← length(solution)

    if k >= 8 then
        Choose 4 distinct random indices 0 <= a < b < c < d < k
        Split solution into 5 segments:
            A ← solution[0 .. a]
            B ← solution[a+1 .. b]
            C ← solution[b+1 .. c]
            D ← solution[c+1 .. d]
            E ← solution[d+1 .. k-1]
        solution ← concatenate(A, D, C, B, E)
    end if

    unselected ← all vertices in {0 .. n-1} not present in solution
    swaps ← min(num_swaps, k, length(unselected))
    Select 'swaps' distinct random positions P in {0 .. k-1}
    Select 'swaps' distinct random vertices U from unselected
    for i ← 0 to swaps - 1 do
        solution[P[i]] ← U[i]
    end for

    return solution
```

## Pseudocode of the methods

```
MSLS(instance, iterations = 400)
    best_solution ← NULL
    best_objective ← +∞

    for i ← 1 to iterations do
        current ← GenerateRandomSolution(instance)
        current ← SteepestLocalSearchWithMoveList(instance, current)

        if Objective(instance, current) < best_objective then
            best_solution ← current
            best_objective ← Objective(instance, current)
        end if
    end for

    return best_solution
```

```
ILS(instance, time_limit)
    start_time ← CurrentTime()

    current ← GenerateRandomSolution(instance)
    current ← SteepestLocalSearchWithMoveList(instance, current)
    ls_runs ← 1

    while CurrentTime() - start_time < time_limit do
        candidate ← Perturb(current, instance.n, num_swaps = 3)
        candidate ← SteepestLocalSearchWithMoveList(instance, candidate)
        ls_runs ← ls_runs + 1

        if Objective(instance, candidate) < Objective(instance, current) then
            current ← candidate
        end if
    end while

    return current, ls_runs
```
## Implementation notes
All methods were implemented using a seed, so the result is fully reproducible.

All methods have the same interface: they take the instance and the starting node and return the solution together with the objective value, which they update incrementally from the deltas. After every run the solution is validated: it must contain exactly `k` nodes, all indices must be in range, there can be no duplicates, and the objective recomputed from scratch must be equal to the value returned by the method. All solutions passed these checks.

# Results

Table: Objective value, average (min - max) over 200 runs (20 runs for MSLS and ILS). The best average and the best solution on each instance are in bold.

| Method | TSPA | TSPB |
|---|---|---|
| Random solution | 261399.3 (232308 - 295992) | 206656.5 (182243 - 225227) |
| Nearest neighbor (end only) | 87476.6 (84362 - 90075) | 59397.3 (56007 - 63166) |
| Nearest neighbor (any position) | 74347.0 (72328 - 77022) | 59475.5 (52915 - 66164) |
| Greedy cycle | 73793.4 (72590 - 75281) | 59649.9 (55655 - 63734) |
| Steepest edges, random start | 76282.2 (73550 - 79026) | 52524.8 (49789 - 55489) |
| Steepest edges (10 candidates) | 76622.4 (73878 - 81704) | 52702.9 (50683 - 55550) |
| Steepest edges, list of moves | 76301.9 (73550 - 79026) | 52531.0 (49789 - 55489) |
| MSLS | 73648.3 (73168 - 73928) | 50156.1 (49292 - 50505) |
| ILS | **71825.9** (**71497** - 72451) | **48413.9** (**48150** - 48953) |

Table: Time of one run in milliseconds.

| Method | TSPA | TSPB |
|---|---|---|
| Random solution | 0.007 | 0.008 |
| Nearest neighbor (end only) | 0.059 | 0.049 |
| Nearest neighbor (any position) | 1.551 | 1.294 |
| Greedy cycle | 2.114 | 2.055 |
| Steepest edges, random start | 9.934 | 9.919 |
| Steepest edges (10 candidates) | 2.928 | 2.948 |
| Steepest edges, list of moves | 2.171 | 2.519 |
| MSLS | 793.625 | 914.291 |
| ILS | 793.732 | 914.452 |

Table: Number of local search runs in ILS, average (min - max) over 20 runs.

| Method | TSPA | TSPB |
|---|---|---|
| ILS | 3383.8 (2614 - 3566) | 3359.1 (2558 - 3705) |

# Visualization of the best solutions

The plots show the best solutions of the steepest edges local search, the list of moves, ils and msls. The size of every node shows its cost, so larger points are more expensive. Grey points are nodes that were not selected, and selected nodes are also coloured by cost (darker means more expensive). The size and colour scales are the same for all methods on one instance. For random starting solutions the red circle marks the number of the run that gave the best solution, which is only the seed of the generator. The best runs of the baseline and the list of moves started from the same solution and ended in the same cycle, only written from a different first node.

![](TSPA_steepest_edges_random.png){width=95%}

![](TSPA_steepest_edges_lm.png){width=95%}

![](TSPA_ils.png){width=95%}

![](TSPA_msls.png){width=95%}

![](TSPB_steepest_edges_random.png){width=95%}

![](TSPB_steepest_edges_lm.png){width=95%}

![](TSPB_ils.png){width=95%}

![](TSPB_msls.png){width=95%}

# Best solutions

Node indices start from 0. The cycle closes from the last node back to the first one.

msls, TSPA (73168):

33, 9, 54, 174, 8, 164, 186, 136, 178, 29, 101, 147, 37, 47, 1, 169, 3, 50, 93, 130, 159, 146, 170, 153, 193, 78, 88, 107, 64, 57, 182, 151, 42, 89, 113, 106, 150, 176, 72, 134, 158, 192, 58, 84, 131, 36, 177, 53, 140, 45, 73, 135, 181, 114, 98, 189, 2, 171, 187, 30, 161, 127, 97, 168, 116, 149, 63, 11, 49, 108, 60, 31, 48, 80, 38, 91, 157, 71, 76, 132, 100, 152, 123, 83, 160, 141, 180, 28, 87, 102, 185, 35, 156, 51, 16, 67, 144, 179, 52, 143

ils, TSPA (71497):

30, 187, 189, 2, 171, 104, 129, 69, 127, 97, 168, 116, 149, 63, 11, 49, 160, 83, 123, 100, 152, 108, 60, 31, 48, 80, 91, 157, 71, 4, 76, 132, 180, 28, 102, 185, 35, 51, 16, 67, 144, 140, 53, 179, 52, 177, 36, 131, 33, 9, 54, 8, 174, 85, 93, 50, 3, 169, 1, 164, 186, 136, 184, 178, 29, 101, 147, 47, 130, 159, 146, 170, 153, 193, 78, 88, 107, 64, 57, 182, 151, 42, 89, 113, 106, 150, 176, 72, 134, 84, 58, 158, 192, 181, 114, 135, 73, 45, 87, 141

msls, TSPB (49292):

74, 171, 99, 163, 31, 67, 66, 24, 34, 152, 181, 179, 87, 82, 85, 59, 51, 167, 73, 151, 3, 184, 46, 72, 117, 8, 120, 133, 136, 172, 160, 69, 183, 130, 191, 30, 21, 38, 154, 140, 47, 64, 40, 60, 157, 45, 134, 175, 71, 155, 97, 26, 125, 177, 170, 115, 6, 197, 29, 132, 178, 65, 145, 28, 149, 37, 116, 147, 121, 198, 96, 48, 89, 57, 185, 76, 162, 192, 54, 187, 70, 190, 81, 94, 105, 61, 196, 114, 10, 90, 129, 127, 80, 52, 182, 153, 14, 110, 2, 20

ils, TSPB (48150):

129, 90, 153, 14, 2, 20, 74, 17, 171, 99, 88, 179, 87, 82, 51, 85, 59, 73, 167, 181, 152, 34, 24, 67, 66, 27, 151, 3, 184, 46, 72, 117, 8, 120, 133, 136, 172, 160, 69, 183, 30, 21, 38, 47, 140, 154, 97, 155, 71, 40, 60, 157, 45, 134, 175, 36, 197, 132, 29, 6, 180, 115, 170, 125, 177, 158, 145, 28, 149, 13, 146, 37, 116, 147, 42, 121, 198, 96, 48, 89, 57, 185, 76, 104, 190, 70, 187, 81, 94, 105, 61, 196, 114, 10, 78, 54, 162, 192, 80, 127

# Solution checker

Every solution was validated in the program as described above. The best solutions of all methods in the table on both instances were also pasted into column F of a copy of the solution checker (by a script, `scripts/checker.py`, which opens the copy in Numbers and reads the total from cell K2).

# Source code

<https://github.com/ZiarnoM/evolutionary-computation>

The new methods are in `src/methods/ils_msls.cpp`. The common code is in `src/core` and the experiment is in `src/main.cpp`. Plots and tables are made by the Python scripts in `scripts`.

# Conclusions

Both multi-start extensions significantly improve solution quality compared to single-run local search and constructive heuristics, with Iterated Local Search (ILS) clearly outperforming Multiple Start Local Search (MSLS) on both instances. On TSPA, ILS achieved an average objective of **71825.9** (best **71497**) compared to **73648.3** (best **73168**) for MSLS—improving upon the single-run steepest local search average (76301.9) by nearly 6%. A similar gain was observed on TSPB, where ILS reached an average of **48413.9** (best **48150**) versus **50156.1** (best **49292**) for MSLS. Furthermore, the worst solutions found by ILS across all 20 runs (72451 on TSPA and 48953 on TSPB) were still better than the best solutions obtained by MSLS.

The superior performance of ILS within the exact same time budget (~794 ms on TSPA and ~914 ms on TSPB) stems from how each method explores the search space:

- **Search efficiency and number of LS descents:** While MSLS performs 400 independent local search runs starting from completely random tours, ILS executed an average of **3383.8** local search runs on TSPA and **3359.1** on TSPB—more than **8.4×** as many descents. Because a perturbed local optimum already preserves the majority of low-cost edges and favorable vertices, each subsequent local search converges in far fewer steps than starting from scratch.
- **Effectiveness of the hybrid perturbation:** Combining a double-bridge (4-opt) move with 3 random node replacements provided an effective balance between diversification and intensification. The 4-opt reconnection alters the global cycle structure in a way that cannot be immediately undone by a single 2-opt step, while swapping 3 vertices allows the search to escape local optima with respect to node selection without destroying the overall tour structure.