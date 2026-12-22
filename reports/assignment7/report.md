---
title: |
  Evolutionary Computation\
  Assignment 7: Large neighborhood search (LNS)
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

In the following, `n` is the number of nodes, `k = ceil(n/2)`, `d` is the distance matrix and `c` is the vector of costs.

## Large neighborhood search

LNS starts from a random solution improved by local search. In every iteration a part of the current solution is removed (destroy) and the solution is completed again by a greedy heuristic (repair). In the second version of the method the result is also improved by local search. The new solution replaces the current one only if it is better.

```
LNS(destroy operator, use_LS, time_limit)
    x = random solution
    x = LocalSearch(x)
    iterations = 0
    while elapsed time < time_limit:
        y = Destroy(x)
        y = Repair(y)
        if use_LS:
            y = LocalSearch(y)
        iterations = iterations + 1
        if f(y) < f(x):
            x = y
    return x, iterations
```

The local search is the steepest one with the exchange of two edges and the exchange of a selected and an unselected node, using the list of improving moves from Assignment 5. It is the fastest of our implementations that search the whole neighborhood, and it is also used in MSLS and ILS.

## Destroy operators

All operators remove `r = 30` of the 100 nodes (30%). The remaining 70 nodes stay in the same order, so a removed node (or subpath) is replaced by an edge between its neighbors. The first three operators are the ones from the assignment, the fourth one is our heuristic rule.

- **Random nodes.** 30 nodes are drawn with equal probability.
- **One subpath.** A random position is drawn and 30 consecutive nodes starting from it are removed.
- **3-5 subpaths.** The number of subpaths `m` is 3, 4 or 5 with equal probability. The 30 removed nodes are divided between the subpaths as equally as possible (10+10+10, 8+8+7+7 or 6+6+6+6+6). The 70 remaining nodes are cut at random places into `m` non-empty parts, which separate the subpaths, so two subpaths never join into one.
- **Weighted nodes.** 30 nodes are drawn one by one without replacement. The probability of drawing node `v` with neighbors `p` and `s` is proportional to `d[p][v] + d[v][s] + c[v]`, so costly nodes and nodes with long edges are removed more often, but every node can be removed. The weights are computed once, before the first node is removed.

```
RemoveSubpaths(x, r, m)
    cut the k - r remaining nodes into m random non-empty parts g[1..m]
    pos = random position in x
    for i = 1..m:
        len = r div m, plus 1 if i <= r mod m
        remove len consecutive nodes of x starting from pos
        pos = pos + len + g[i]
```

One subpath is the same procedure with `m = 1`.

```
RemoveWeighted(x, r)
    for every node v of x with neighbors p, s:
        weight(v) = d[p][v] + d[v][s] + c[v]
    repeat r times:
        draw v with probability weight(v) / sum of weights
        remove v, weight(v) = 0
```

The repair described below builds a path, so at the end every destroy operator breaks the remaining cycle at a random edge, each with the same probability.

## Repair operator

The best greedy heuristics from the previous assignments use the weighted criterion (2-regret and the best change of the objective with equal weights) from Assignment 2, but a different one is better on each instance. On TSPA it was the greedy cycle (average 73353.5, nearest neighbor 75549.4) and on TSPB the nearest neighbor with insertion at any position (average 55698.9, greedy cycle 57863.3). We tried both as the repair operator with all destroy operators, with and without local search. The nearest neighbor gave a better average in all 16 cases, so we use it.

\newpage

```
Repair(path)
    for every unselected node j:
        find the smallest and second smallest delta of inserting j into path,
        best1(j) and best2(j)
    while |path| < k:
        j = unselected node with the highest best2(j) - 2 * best1(j)
        insert j at the position of best1(j), between a and b
        for every unselected node i:
            if best1(i) or best2(i) was the insertion between a and b:
                search all positions again for i
            else:
                compare best1(i) and best2(i) with insertions into (a, j) and (j, b)
    close the path with the edge (last node, first node)
    return the cycle
```

The delta of inserting `j` between `a` and `b` is `d[a][j] + d[j][b] - d[a][b] + c[j]`. Before the first and after the last node it is one edge plus `c[j]`. The criterion `best2 - 2*best1` is `regret - best1`, the same as in Assignment 2. Nodes removed by the destroy operator can be inserted again.

In Assignment 2 all insertions were computed again in every step. Here an insertion changes only one edge of the path, so the two best insertions of every node are kept between the steps and are searched again only when one of them is no longer possible. A unit test checks that this version, started from a single node, gives exactly the same solutions as the heuristic from Assignment 2 for all 200 starting nodes on both instances.

## Implementation notes

After every run the solution is validated: it must contain exactly `k` nodes, all indices must be in range, there can be no duplicates, and the objective recomputed from scratch must be equal to the value returned by the method. All 1600 solutions of the experiment passed these checks. Unit tests also check that every destroy operator leaves 70 nodes in the original order and that the subpath operators remove one or 3-5 separate subpaths.

The random generator is seeded with the number of the run, but MSLS is the only one of the long methods that gives the same result every time. ILS and LNS stop after a time limit, so the number of iterations and the result can change slightly between executions. The program was compiled with Apple clang with `-O2` and run on an Apple M2 Pro.

# Results

MSLS, ILS and all versions of LNS were run 20 times on each instance, the other methods 200 times. The time limit of ILS and LNS is the average time of MSLS (400 local searches) on the same instance. It includes the initial solution and its local search. The times in the Assignment 6 report (794 and 914 ms) were measured on a different computer, so MSLS and ILS were run again here and the time limits are 487 ms on TSPA and 470 ms on TSPB. For this reason the results of MSLS and ILS are a little different from the previous report.

Table: Objective value, average (min - max). The best average and the best solution on each instance are in bold.

| Method | TSPA | TSPB |
|---|---|---|
| Greedy cycle, weighted | 73353.5 (72011 - 75532) | 57863.3 (52731 - 63370) |
| NN (any position), weighted | 75549.4 (72419 - 78504) | 55698.9 (50485 - 61406) |
| Steepest edges, list of moves | 76205.3 (73859 - 80012) | 52622.6 (50429 - 55421) |
| MSLS | 73697.8 (73013 - 74038) | 50080.2 (49334 - 50524) |
| ILS | 71672.8 (**71503** - 72121) | **48339.5** (**48175** - 48554) |
| LNS, random nodes | 72091.4 (71558 - 72665) | 49131.8 (48195 - 50613) |
| LNS, one subpath | 71917.6 (71657 - 72614) | 49521.8 (48902 - 50422) |
| LNS, 3-5 subpaths | 71650.5 (71582 - 71705) | 48862.9 (48267 - 49772) |
| LNS, weighted nodes | 72125.1 (71583 - 72936) | 49122.7 (48229 - 50672) |
| LNS + LS, random nodes | 72033.9 (71558 - 72707) | 48813.7 (48182 - 49458) |
| LNS + LS, one subpath | 71676.6 (71583 - 71789) | 48407.0 (48270 - 48751) |
| LNS + LS, 3-5 subpaths | **71646.3** (71566 - 72045) | 48616.8 (48221 - 49138) |
| LNS + LS, weighted nodes | 72020.1 (71583 - 72763) | 48832.1 (48222 - 49481) |

Table: Average time of one run in milliseconds.

| Method | TSPA | TSPB |
|---|---|---|
| Greedy cycle, weighted | 1.742 | 0.956 |
| NN (any position), weighted | 1.573 | 0.920 |
| Steepest edges, list of moves | 1.918 | 1.224 |
| MSLS | 487.110 | 469.768 |
| ILS | 487.181 | 469.820 |
| LNS, random nodes | 487.170 | 469.822 |
| LNS, one subpath | 487.224 | 469.850 |
| LNS, 3-5 subpaths | 487.178 | 469.827 |
| LNS, weighted nodes | 487.158 | 469.825 |
| LNS + LS, random nodes | 487.203 | 469.871 |
| LNS + LS, one subpath | 487.234 | 469.870 |
| LNS + LS, 3-5 subpaths | 487.210 | 469.919 |
| LNS + LS, weighted nodes | 487.227 | 469.835 |

The first three methods take about 1 ms, so their times are less stable. In Assignment 5 the same local search took 1.17 ms on TSPA and 1.14 ms on TSPB.

\newpage

Table: Number of iterations of the main loop, average (min - max) over 20 runs. In ILS one iteration is a perturbation and a local search.

| Method | TSPA | TSPB |
|---|---|---|
| ILS | 3920.8 (3887 - 3961) | 3834.6 (3795 - 3880) |
| LNS, random nodes | 5006.5 (4921 - 5096) | 4825.6 (4739 - 4925) |
| LNS, one subpath | 3032.5 (2562 - 3135) | 2971.7 (2829 - 3157) |
| LNS, 3-5 subpaths | 3917.6 (3878 - 3962) | 3754.6 (3646 - 3920) |
| LNS, weighted nodes | 4948.6 (4852 - 5026) | 4700.6 (4573 - 4822) |
| LNS + LS, random nodes | 2807.7 (2730 - 2852) | 2678.2 (2622 - 2753) |
| LNS + LS, one subpath | 2063.7 (2013 - 2082) | 1942.3 (1882 - 1969) |
| LNS + LS, 3-5 subpaths | 2416.8 (2390 - 2441) | 2320.2 (2285 - 2365) |
| LNS + LS, weighted nodes | 2769.7 (2670 - 2823) | 2633.0 (2548 - 2678) |

# Visualization of the best solutions

The plots show the best solution of every version of LNS. The size of every node shows its cost, so larger points are more expensive. Grey points are nodes that were not selected, and selected nodes are also coloured by cost (darker means more expensive). The size and colour scales are the same for all methods on one instance.

![](TSPA_lns_nodes.png){width=49%} ![](TSPA_lns_nodes_ls.png){width=49%}

![](TSPA_lns_subpath.png){width=49%} ![](TSPA_lns_subpath_ls.png){width=49%}

![](TSPA_lns_subpaths.png){width=49%} ![](TSPA_lns_subpaths_ls.png){width=49%}

![](TSPA_lns_weighted.png){width=49%} ![](TSPA_lns_weighted_ls.png){width=49%}

![](TSPB_lns_nodes.png){width=49%} ![](TSPB_lns_nodes_ls.png){width=49%}

![](TSPB_lns_subpath.png){width=49%} ![](TSPB_lns_subpath_ls.png){width=49%}

![](TSPB_lns_subpaths.png){width=49%} ![](TSPB_lns_subpaths_ls.png){width=49%}

![](TSPB_lns_weighted.png){width=49%} ![](TSPB_lns_weighted_ls.png){width=49%}

# Best solutions

Node indices start from 0. The cycle closes from the last node back to the first one.

LNS, random nodes, TSPA (71558):

171, 2, 189, 187, 30, 141, 87, 45, 73, 135, 114, 181, 192, 158, 58, 84, 134, 138, 182, 57, 64, 107, 88, 78, 193, 153, 170, 146, 159, 130, 47, 147, 101, 29, 178, 184, 136, 186, 164, 85, 1, 169, 3, 50, 93, 113, 89, 42, 151, 106, 150, 176, 174, 8, 54, 9, 33, 131, 36, 177, 52, 179, 53, 140, 144, 67, 16, 51, 35, 185, 102, 28, 180, 132, 76, 4, 71, 157, 91, 80, 48, 31, 60, 108, 152, 100, 123, 83, 160, 49, 11, 63, 149, 116, 168, 97, 127, 69, 129, 104

LNS, one subpath, TSPA (71657):

192, 181, 114, 135, 73, 45, 185, 102, 87, 141, 30, 187, 189, 2, 171, 92, 104, 129, 69, 127, 97, 160, 83, 123, 100, 152, 108, 49, 11, 168, 63, 149, 116, 60, 31, 48, 80, 91, 157, 71, 4, 76, 132, 180, 28, 156, 35, 51, 16, 67, 144, 140, 53, 179, 52, 177, 36, 131, 33, 9, 54, 8, 142, 164, 186, 136, 163, 29, 178, 1, 169, 3, 50, 93, 47, 130, 159, 146, 170, 153, 193, 78, 88, 107, 64, 57, 182, 151, 42, 89, 113, 106, 150, 174, 176, 72, 134, 84, 58, 158

LNS, 3-5 subpaths, TSPA (71582):

171, 2, 189, 187, 30, 141, 87, 45, 73, 135, 114, 181, 192, 158, 58, 84, 134, 72, 176, 174, 150, 106, 113, 89, 42, 151, 138, 182, 57, 64, 107, 88, 78, 193, 153, 170, 146, 159, 130, 47, 93, 50, 3, 169, 1, 101, 29, 178, 184, 136, 186, 164, 142, 8, 54, 9, 33, 131, 36, 177, 52, 179, 53, 140, 144, 67, 16, 51, 35, 185, 102, 28, 180, 132, 76, 4, 71, 157, 91, 80, 48, 31, 60, 108, 152, 100, 123, 83, 160, 49, 11, 63, 149, 116, 168, 97, 127, 69, 129, 104

LNS, weighted nodes, TSPA (71583):

2, 189, 187, 30, 141, 87, 45, 73, 135, 114, 181, 192, 158, 58, 84, 134, 72, 176, 174, 150, 106, 113, 89, 42, 151, 138, 182, 57, 64, 107, 88, 78, 193, 153, 170, 146, 159, 130, 47, 93, 50, 3, 169, 1, 101, 29, 178, 184, 136, 186, 164, 142, 8, 54, 9, 33, 131, 36, 177, 52, 179, 53, 140, 144, 67, 16, 51, 35, 185, 102, 28, 180, 132, 76, 4, 71, 157, 91, 80, 48, 31, 60, 116, 149, 63, 168, 11, 49, 108, 152, 100, 123, 83, 160, 97, 127, 69, 129, 104, 171

LNS + LS, random nodes, TSPA (71558):

171, 2, 189, 187, 30, 141, 87, 45, 73, 135, 114, 181, 192, 158, 58, 84, 134, 138, 182, 57, 64, 107, 88, 78, 193, 153, 170, 146, 159, 130, 47, 147, 101, 29, 178, 184, 136, 186, 164, 85, 1, 169, 3, 50, 93, 113, 89, 42, 151, 106, 150, 176, 174, 8, 54, 9, 33, 131, 36, 177, 52, 179, 53, 140, 144, 67, 16, 51, 35, 185, 102, 28, 180, 132, 76, 4, 71, 157, 91, 80, 48, 31, 60, 108, 152, 100, 123, 83, 160, 49, 11, 63, 149, 116, 168, 97, 127, 69, 129, 104

LNS + LS, one subpath, TSPA (71583):

100, 152, 108, 49, 11, 168, 63, 149, 116, 60, 31, 48, 80, 91, 157, 71, 4, 76, 132, 180, 28, 102, 185, 35, 51, 16, 67, 144, 140, 53, 179, 52, 177, 36, 131, 33, 9, 54, 8, 142, 164, 186, 136, 184, 178, 29, 101, 1, 169, 3, 50, 93, 47, 130, 159, 146, 170, 153, 193, 78, 88, 107, 64, 57, 182, 138, 151, 42, 89, 113, 106, 150, 174, 176, 72, 134, 84, 58, 158, 192, 181, 114, 135, 73, 45, 87, 141, 30, 187, 189, 2, 171, 104, 129, 69, 127, 97, 160, 83, 123

LNS + LS, 3-5 subpaths, TSPA (71566):

171, 2, 189, 187, 30, 141, 87, 45, 73, 135, 114, 181, 192, 158, 58, 84, 134, 72, 176, 150, 106, 89, 42, 151, 138, 182, 57, 64, 107, 88, 78, 193, 153, 170, 146, 159, 130, 47, 147, 101, 29, 178, 184, 136, 186, 164, 1, 169, 3, 50, 93, 85, 174, 8, 54, 9, 33, 131, 36, 177, 52, 179, 53, 140, 144, 67, 16, 51, 35, 185, 102, 28, 180, 132, 76, 4, 71, 157, 91, 80, 48, 31, 60, 116, 149, 63, 168, 11, 49, 108, 152, 100, 123, 83, 160, 97, 127, 69, 129, 104

LNS + LS, weighted nodes, TSPA (71583):

171, 104, 129, 69, 127, 97, 160, 83, 123, 100, 152, 108, 49, 11, 168, 63, 149, 116, 60, 31, 48, 80, 91, 157, 71, 4, 76, 132, 180, 28, 102, 185, 35, 51, 16, 67, 144, 140, 53, 179, 52, 177, 36, 131, 33, 9, 54, 8, 142, 164, 186, 136, 184, 178, 29, 101, 1, 169, 3, 50, 93, 47, 130, 159, 146, 170, 153, 193, 78, 88, 107, 64, 57, 182, 138, 151, 42, 89, 113, 106, 150, 174, 176, 72, 134, 84, 58, 158, 192, 181, 114, 135, 73, 45, 87, 141, 30, 187, 189, 2

LNS, random nodes, TSPB (48195):

69, 160, 172, 136, 133, 120, 8, 117, 72, 46, 184, 3, 151, 27, 66, 67, 24, 34, 152, 181, 167, 73, 59, 85, 51, 82, 87, 179, 88, 99, 171, 17, 74, 20, 2, 14, 153, 90, 129, 80, 127, 10, 114, 196, 61, 105, 94, 81, 190, 70, 187, 54, 192, 162, 76, 185, 57, 89, 156, 48, 96, 198, 121, 42, 147, 116, 37, 146, 13, 149, 28, 145, 158, 177, 125, 170, 115, 180, 6, 29, 132, 197, 36, 62, 175, 134, 45, 157, 60, 40, 71, 155, 97, 154, 140, 47, 38, 21, 30, 183

LNS, one subpath, TSPB (48902):

27, 66, 67, 24, 34, 152, 181, 167, 73, 59, 85, 51, 179, 82, 87, 88, 99, 171, 17, 74, 20, 2, 14, 153, 90, 129, 127, 80, 192, 162, 54, 78, 10, 114, 196, 187, 70, 190, 77, 104, 76, 185, 57, 89, 156, 48, 96, 198, 121, 50, 42, 147, 116, 37, 146, 13, 149, 28, 145, 158, 125, 170, 115, 180, 6, 29, 132, 197, 36, 62, 175, 134, 45, 157, 60, 40, 71, 155, 97, 154, 140, 47, 38, 21, 30, 183, 168, 69, 160, 172, 136, 133, 120, 8, 117, 72, 46, 184, 3, 151

LNS, 3-5 subpaths, TSPB (48267):

74, 20, 2, 14, 153, 90, 129, 127, 80, 192, 162, 54, 78, 10, 114, 196, 61, 105, 94, 81, 70, 190, 104, 76, 185, 57, 89, 156, 48, 96, 198, 121, 42, 147, 116, 37, 146, 13, 149, 28, 145, 65, 178, 103, 132, 29, 6, 197, 36, 62, 175, 134, 45, 157, 60, 40, 71, 155, 115, 170, 177, 125, 26, 154, 140, 47, 38, 21, 30, 183, 189, 69, 160, 172, 136, 133, 120, 117, 72, 46, 184, 3, 151, 98, 167, 73, 59, 85, 51, 82, 87, 179, 181, 152, 34, 24, 67, 99, 171, 17

LNS, weighted nodes, TSPB (48229):

183, 189, 69, 160, 172, 136, 133, 120, 72, 46, 184, 3, 151, 27, 66, 67, 24, 34, 152, 181, 167, 73, 59, 85, 51, 82, 87, 179, 88, 99, 171, 17, 74, 20, 2, 14, 153, 90, 129, 80, 127, 10, 114, 196, 61, 105, 94, 81, 190, 70, 187, 54, 192, 162, 76, 185, 57, 89, 156, 48, 96, 198, 121, 42, 147, 116, 37, 146, 13, 149, 28, 145, 65, 178, 103, 132, 29, 6, 197, 36, 62, 175, 134, 45, 157, 60, 40, 71, 155, 115, 170, 177, 125, 26, 154, 140, 47, 38, 21, 30

LNS + LS, random nodes, TSPB (48182):

96, 198, 121, 42, 147, 116, 37, 146, 13, 149, 28, 145, 158, 177, 125, 170, 115, 180, 6, 29, 132, 197, 36, 62, 175, 134, 45, 157, 60, 40, 71, 155, 97, 154, 140, 47, 38, 21, 30, 183, 189, 69, 160, 172, 136, 133, 120, 8, 117, 72, 46, 184, 3, 151, 27, 66, 67, 24, 34, 152, 181, 167, 73, 59, 85, 51, 82, 87, 179, 88, 99, 171, 17, 74, 20, 2, 14, 153, 90, 129, 80, 127, 10, 114, 196, 61, 105, 94, 81, 190, 70, 187, 54, 192, 162, 76, 185, 57, 89, 48

LNS + LS, one subpath, TSPB (48270):

69, 160, 172, 136, 133, 120, 8, 117, 72, 46, 184, 3, 151, 98, 34, 24, 67, 152, 181, 167, 73, 59, 85, 51, 179, 82, 87, 88, 99, 171, 17, 74, 20, 2, 14, 153, 90, 129, 127, 80, 192, 162, 54, 78, 10, 114, 196, 61, 105, 94, 81, 70, 190, 104, 76, 185, 57, 89, 156, 48, 96, 198, 121, 42, 147, 116, 37, 146, 13, 149, 28, 145, 158, 177, 125, 170, 115, 180, 6, 29, 132, 197, 36, 62, 175, 134, 45, 157, 60, 40, 71, 155, 97, 154, 140, 47, 38, 21, 30, 183

LNS + LS, 3-5 subpaths, TSPB (48221):

103, 178, 65, 145, 28, 149, 13, 146, 37, 116, 147, 42, 121, 198, 96, 48, 89, 57, 185, 76, 104, 190, 70, 187, 81, 94, 105, 61, 196, 114, 10, 78, 54, 162, 192, 80, 127, 129, 90, 153, 14, 2, 20, 74, 17, 171, 99, 88, 179, 87, 82, 51, 85, 59, 73, 167, 181, 152, 34, 24, 67, 66, 27, 151, 3, 184, 46, 72, 120, 133, 136, 172, 160, 69, 189, 183, 30, 21, 38, 47, 140, 154, 26, 125, 170, 115, 155, 71, 40, 60, 157, 45, 134, 175, 62, 36, 197, 6, 29, 132

LNS + LS, weighted nodes, TSPB (48222):

21, 30, 183, 69, 160, 172, 136, 133, 120, 72, 46, 184, 3, 151, 27, 66, 67, 24, 34, 152, 181, 167, 73, 59, 85, 51, 82, 87, 179, 88, 99, 171, 17, 74, 20, 2, 14, 153, 90, 129, 127, 80, 192, 162, 54, 78, 10, 114, 196, 61, 105, 94, 81, 187, 70, 190, 104, 76, 185, 57, 89, 156, 48, 96, 198, 121, 42, 147, 116, 37, 146, 13, 149, 28, 145, 158, 177, 125, 170, 115, 180, 6, 29, 132, 197, 36, 62, 175, 134, 45, 157, 60, 40, 71, 155, 97, 154, 140, 47, 38

# Solution checker

Every solution was validated in the program as described above. The best solutions of all methods in the tables on both instances were also pasted into column F of a copy of the solution checker (by a script, `scripts/checker.py`, which opens the copy in Numbers and reads the total from cell K2). All 26 totals were the same as ours.

# Source code

<https://github.com/ZiarnoM/evolutionary-computation/tree/assignment-7>

The new method is in `src/methods/lns.cpp`. MSLS and ILS are in `src/methods/ils_msls.cpp`. The common code is in `src/core` and the experiment is in `src/main.cpp`. Plots and tables are made by the Python scripts in `scripts`.

# Conclusions

Every version of LNS has a better average than MSLS in the same time. The best version on TSPA is 3-5 subpaths with local search (71646.3, 2.8% better than MSLS), and on TSPB one subpath with local search (48407.0, 3.3% better). On TSPA even the worst run of every LNS version was better than the best run of MSLS. MSLS starts every local search from a new random solution, while LNS keeps 70% of a good solution and uses the time to improve it.

The best versions of LNS are on the same level as ILS. On TSPA the average of 3-5 subpaths is better than ILS by 26.5 with local search and by 22.3 without it, which is less than 0.04% and smaller than the spread between runs. On TSPB ILS is the best method, 67.5 (0.14%) better than one subpath with local search. ILS also found the best single solution on both instances (71503 and 48175).

Local search after the repair improved the average for every destroy operator on both instances, although it reduced the number of iterations by 32-45%. The gain depends on the operator. It is the largest for one subpath (241.0 on TSPA and 1114.8 on TSPB), which is the worst operator on TSPB without local search and the best one with it. One subpath leaves the whole rest of the cycle unchanged, so without local search an iteration probably changes the solution mostly around one gap. For 3-5 subpaths on TSPA the gain is only 4.2, so there the repair alone is enough.

Removing subpaths worked better than removing single nodes. With local search, both subpath operators have better averages than random nodes on both instances. A probable reason is that when single nodes are removed, most of their neighbors stay in the solution, and the greedy repair often puts the same nodes back in the same places. After removing a longer subpath the repair has more freedom to build a different path.

Our weighted rule did not help. Its averages differ from random nodes by at most 34, in both directions, while the standard deviation between runs is over 300. A good solution has few costly nodes and long edges, so the weights are probably too similar to change much, and some long edges are necessary to connect distant groups of nodes.

The repair heuristic alone gives 75549.4 on TSPA and 55698.9 on TSPB, much worse than the local search on TSPB. Inside LNS the same heuristic gives solutions 4.5-13% better, because it only has to complete 30% of a solution that is already good, and a bad result is simply rejected.
