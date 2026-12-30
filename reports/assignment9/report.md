---
title: |
  Evolutionary Computation\
  Assignment 9: Hybrid evolutionary algorithm (HEA)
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

As in the previous assignments, the local search engine used to initialize the population and refine offspring is the steepest descent local search with 2-opt intra-route edge exchanges and inter-route node replacements, accelerated with a list of improving moves (`steepest_edges_lm_inplace`).

In the following, `d` is the distance matrix and `c` is the vector of costs. For a 2-opt move that removes the edges `a->b` and `c->d` and adds `a-c` and `b-d` the change of the objective is `d[a][c] + d[b][d] - d[a][b] - d[c][d]`. For replacing a selected node `v` with neighbors `p` and `s` by an unselected node `u` it is `d[p][u] + d[u][s] - d[p][v] - d[v][s] + c[u] - c[v]`.

**Hybrid Evolutionary Algorithm (HEA)**

HEA is a **steady-state** evolutionary algorithm operating on an **elite population of 20 unique local optima**. Duplicate solutions are prevented by rejecting any individual whose objective value already exists in the population.

1. **Initialization:** 20 random solutions are generated and optimized with `steepest_edges_lm_inplace` until the population contains 20 individuals with distinct objective values.
2. **Selection:** In each iteration, two distinct parents are selected uniformly at random from the population.
3. **Recombination:** An offspring is created using one of the two recombination operators described below.
4. **Local Search (optional):** Depending on the tested variant, `steepest_edges_lm_inplace` is applied to the offspring.
5. **Replacement:** If the offspring has a unique objective value in the population and is strictly better than the worst individual currently in the population, it replaces that worst individual.

The algorithm runs until the stopping condition is met: the average running time of MSLS on the given instance (matching the time budget of ILS and LNS).

## Recombination operators

**Operator 1 (`hea_op1_ls`) — Common subpaths + random fill**

Extracts all common nodes and common undirected edges present in both parents. These form a collection of maximal common subpaths (including single-node subpaths). Random unselected nodes are then added as single-node subpaths until the total node count reaches `k = select_count()`. Finally, all subpaths are shuffled in random order, each multi-node subpath is randomly oriented (reversed with 50% probability), and they are concatenated into the offspring cycle.

**Operator 2 (`hea_op2_ls` and `hea_op2_no_ls`) — Parent filtering + greedy repair**

Randomly chooses one parent as the base solution and removes all nodes that are not present in the other parent, preserving both the relative order and traversal direction of the remaining nodes. The partial tour is then repaired back to `k` nodes using the weighted 2-regret greedy cycle insertion heuristic (`w = 0.5`). We test this operator both **with local search** after recombination (`hea_op2_ls`) and **without local search** (`hea_op2_no_ls`), while still applying local search to the initial population in both cases.

## Pseudocode of the methods


```

RecombineOp1(instance, p1, p2)
Find all common nodes and common undirected edges between p1 and p2
Extract maximal common subpaths from the common-edge adjacency graph
Add (k - common_nodes_count) random unselected nodes as single-node subpaths
Shuffle all subpaths randomly
For each subpath with length > 1 do
With probability 0.5 reverse the subpath
Concatenate all subpaths into child
return child

```


```

RecombineOp2(instance, p1, p2)
Choose one parent randomly as base, the other as other
child ← [v in base if v is present in other]   // preserves order and direction
Repair child to k nodes using weighted 2-regret greedy cycle insertion (w = 0.5)
return child

```


```

HEA(instance, op, use_ls, time_limit)
start_time ← CurrentTime()
pop ← empty list (max size POP_SIZE = 20)

```

```
while length(pop) < POP_SIZE do
    ind ← GenerateRandomSolution(instance)
    ind ← SteepestLocalSearchWithMoveList(instance, ind)
    if Objective(ind) not in Objectives(pop) then
        add ind to pop
    end if
end while

iterations ← 0
while CurrentTime() - start_time < time_limit do
    Select two distinct parents p1, p2 uniformly at random from pop

    if op = Op1 then
        child ← RecombineOp1(instance, p1, p2)
    else
        child ← RecombineOp2(instance, p1, p2)
    end if

    if use_ls then
        child ← SteepestLocalSearchWithMoveList(instance, child)
    end if
    iterations ← iterations + 1

    worst ← individual in pop with highest objective
    if Objective(child) < Objective(worst) and Objective(child) not in Objectives(pop) then
        replace worst in pop with child
    end if
end while

return individual in pop with lowest objective, iterations

```


## Implementation notes

All methods use deterministic seeds, so every run is fully reproducible. All solutions returned by HEA are validated by the same checker as in previous assignments: exactly `k = 100` unique in-range node indices, and incrementally tracked objective equal to the objective recomputed from scratch.

# Results

Table: Objective value, average (min - max) over 20 runs (same time budget as MSLS/ILS/LNS). The best average and the best solution on each instance are in bold.

| Method | TSPA | TSPB |
|---|---|---|
| MSLS | 73648.3 (73168 - 73928) | 50156.1 (49292 - 50505) |
| ILS | 71788.4 (71497 - 72451) | 48421.1 (**48150** - 48953) |
| LNS + LS, 3-5 subpaths | 71646.3 (71566 - 72045) | 48616.8 (48221 - 49138) |
| hea_op1_ls | **71563.4** (**71484** - 71764) | **48402.2** (48213 - 48625) |
| hea_op2_ls | 72563.9 (72066 - 73028) | 48962.3 (48295 - 49616) |
| hea_op2_no_ls | 72787.1 (72285 - 73148) | 49344.1 (48834 - 50056) |

Table: Time of one run in milliseconds (average).

| Method | TSPA | TSPB |
|---|---|---|
| MSLS | 1023.123 | 783.002 |
| ILS | 1023.918 | 783.131 |
| LNS + LS, 3-5 subpaths | 1023.711 | 783.092 |
| hea_op1_ls | 1023.277 | 783.136 |
| hea_op2_ls | 1023.401 | 783.258 |
| hea_op2_no_ls | 1023.340 | 783.267 |

Table: Number of iterations, average (min - max) over 20 runs.

| Method | TSPA | TSPB |
|---|---|---|
| ILS | 3825.8 (2802 - 4297) | 3205.9 (2707 - 3432) |
| LNS, 3-5 subpaths | 3917.6 (3878 - 3962) | 3754.6 (3646 - 3920) |
| hea_op1_ls | 3383.3 (2532 - 3700) | 2454.9 (2015 - 3142) |
| hea_op2_ls | 2265.7 (1559 - 2959) | 1857.4 (1123 - 3154) |
| hea_op2_no_ls | 3951.8 (2501 - 8150) | 3132.1 (1316 - 8588) |

# Visualization of the best solutions

The plots show the best solutions of the HEA variants on both instances. The size of every node shows its cost, so larger points are more expensive. Grey points are nodes that were not selected, and selected nodes are also coloured by cost (darker means more expensive). The size and colour scales are the same for all methods on one instance.

![](TSPA_hea_op1_ls.png){width=95%}

![](TSPA_hea_op2_ls.png){width=95%}

![](TSPA_hea_op2_no_ls.png){width=95%}

![](TSPB_hea_op1_ls.png){width=95%}

![](TSPB_hea_op2_ls.png){width=95%}

![](TSPB_hea_op2_no_ls.png){width=95%}

# Best solutions

Node indices start from 0. The cycle closes from the last node back to the first one.

MSLS, TSPA (73168):

33, 9, 54, 174, 8, 164, 186, 136, 178, 29, 101, 147, 37, 47, 1, 169, 3, 50, 93, 130, 159, 146, 170, 153, 193, 78, 88, 107, 64, 57, 182, 151, 42, 89, 113, 106, 150, 176, 72, 134, 158, 192, 58, 84, 131, 36, 177, 53, 140, 45, 73, 135, 181, 114, 98, 189, 2, 171, 187, 30, 161, 127, 97, 168, 116, 149, 63, 11, 49, 108, 60, 31, 48, 80, 38, 91, 157, 71, 76, 132, 100, 152, 123, 83, 160, 141, 180, 28, 87, 102, 185, 35, 156, 51, 16, 67, 144, 179, 52, 143

ILS, TSPA (71497):

30, 187, 189, 2, 171, 104, 129, 69, 127, 97, 168, 116, 149, 63, 11, 49, 160, 83, 123, 100, 152, 108, 60, 31, 48, 80, 91, 157, 71, 4, 76, 132, 180, 28, 102, 185, 35, 51, 16, 67, 144, 140, 53, 179, 52, 177, 36, 131, 33, 9, 54, 8, 174, 85, 93, 50, 3, 169, 1, 164, 186, 136, 184, 178, 29, 101, 147, 47, 130, 159, 146, 170, 153, 193, 78, 88, 107, 64, 57, 182, 151, 42, 89, 113, 106, 150, 176, 72, 134, 84, 58, 158, 192, 181, 114, 135, 73, 45, 87, 141

hea_op1_ls, TSPA (71484):

3, 50, 93, 85, 174, 8, 54, 9, 33, 131, 36, 177, 52, 179, 53, 140, 144, 67, 16, 51, 156, 35, 185, 102, 28, 180, 132, 76, 4, 71, 157, 91, 80, 48, 31, 60, 116, 149, 63, 168, 49, 108, 152, 100, 123, 83, 160, 97, 127, 69, 129, 104, 171, 2, 189, 187, 30, 141, 87, 45, 73, 135, 114, 181, 192, 158, 58, 84, 134, 72, 176, 150, 106, 113, 89, 42, 151, 182, 57, 64, 107, 88, 78, 193, 153, 170, 146, 159, 130, 47, 147, 101, 29, 178, 184, 136, 186, 164, 1, 169

hea_op2_ls, TSPA (72066):

71, 4, 76, 132, 90, 123, 100, 38, 91, 80, 48, 31, 108, 152, 49, 60, 116, 149, 63, 168, 97, 127, 161, 30, 187, 171, 2, 189, 141, 87, 28, 180, 156, 35, 185, 45, 73, 135, 114, 181, 192, 158, 58, 84, 134, 72, 176, 150, 106, 89, 42, 151, 138, 182, 57, 64, 107, 88, 78, 193, 153, 170, 146, 159, 130, 93, 3, 1, 169, 50, 47, 147, 101, 29, 178, 184, 136, 186, 164, 85, 174, 8, 54, 9, 33, 131, 36, 177, 52, 179, 53, 140, 144, 67, 16, 51, 139, 112, 115, 157

hea_op2_no_ls, TSPA (72285):

35, 16, 51, 139, 112, 115, 157, 71, 4, 76, 132, 90, 123, 100, 38, 91, 80, 48, 31, 60, 108, 152, 49, 11, 149, 116, 63, 168, 127, 97, 161, 171, 2, 189, 187, 30, 141, 180, 28, 87, 45, 140, 73, 135, 114, 181, 192, 158, 58, 84, 134, 72, 176, 174, 150, 106, 113, 89, 42, 151, 138, 182, 57, 64, 107, 88, 78, 193, 153, 75, 170, 146, 159, 130, 47, 93, 50, 3, 169, 1, 178, 29, 163, 136, 186, 164, 142, 8, 9, 54, 33, 131, 36, 177, 52, 179, 53, 144, 67, 185

MSLS, TSPB (49292):

74, 171, 99, 163, 31, 67, 66, 24, 34, 152, 181, 179, 87, 82, 85, 59, 51, 167, 73, 151, 3, 184, 46, 72, 117, 8, 120, 133, 136, 172, 160, 69, 183, 130, 191, 30, 21, 38, 154, 140, 47, 64, 40, 60, 157, 45, 134, 175, 71, 155, 97, 26, 125, 177, 170, 115, 6, 197, 29, 132, 178, 65, 145, 28, 149, 37, 116, 147, 121, 198, 96, 48, 89, 57, 185, 76, 162, 192, 54, 187, 70, 190, 81, 94, 105, 61, 196, 114, 10, 90, 129, 127, 80, 52, 182, 153, 14, 110, 2, 20

ILS, TSPB (48150):

129, 90, 153, 14, 2, 20, 74, 17, 171, 99, 88, 179, 87, 82, 51, 85, 59, 73, 167, 181, 152, 34, 24, 67, 66, 27, 151, 3, 184, 46, 72, 117, 8, 120, 133, 136, 172, 160, 69, 183, 30, 21, 38, 47, 140, 154, 97, 155, 71, 40, 60, 157, 45, 134, 175, 36, 197, 132, 29, 6, 180, 115, 170, 125, 177, 158, 145, 28, 149, 13, 146, 37, 116, 147, 42, 121, 198, 96, 48, 89, 57, 185, 76, 104, 190, 70, 187, 81, 94, 105, 61, 196, 114, 10, 78, 54, 162, 192, 80, 127

hea_op1_ls, TSPB (48213):

151, 3, 184, 86, 46, 72, 117, 8, 120, 133, 136, 172, 160, 69, 183, 30, 21, 38, 47, 140, 154, 97, 155, 71, 40, 60, 157, 45, 134, 175, 36, 197, 132, 29, 6, 115, 170, 125, 177, 158, 145, 28, 149, 13, 146, 37, 116, 147, 42, 121, 198, 96, 48, 156, 89, 57, 185, 76, 104, 190, 70, 187, 81, 94, 105, 61, 196, 114, 10, 78, 54, 162, 192, 80, 127, 129, 90, 153, 14, 2, 20, 74, 171, 99, 88, 179, 87, 82, 51, 85, 59, 73, 167, 181, 152, 34, 24, 67, 66, 27

hea_op2_ls, TSPB (48295):

171, 99, 67, 24, 34, 152, 181, 179, 87, 82, 85, 59, 51, 167, 73, 98, 151, 3, 184, 46, 72, 117, 8, 120, 133, 136, 172, 160, 69, 189, 183, 30, 21, 38, 47, 140, 154, 97, 155, 71, 40, 60, 157, 45, 134, 175, 62, 36, 197, 132, 29, 6, 180, 115, 170, 125, 177, 158, 145, 28, 149, 13, 146, 37, 116, 147, 42, 121, 198, 96, 48, 156, 89, 57, 185, 76, 162, 192, 54, 187, 70, 190, 81, 94, 105, 61, 196, 114, 10, 90, 129, 127, 80, 182, 153, 14, 2, 20, 74, 17

hea_op2_no_ls, TSPB (48834):

171, 99, 67, 24, 34, 152, 181, 179, 87, 82, 85, 59, 51, 167, 73, 98, 151, 184, 3, 46, 72, 117, 8, 120, 133, 136, 172, 160, 69, 64, 47, 140, 154, 97, 155, 71, 40, 60, 157, 45, 134, 175, 62, 36, 197, 132, 29, 6, 115, 170, 125, 177, 158, 145, 28, 149, 13, 146, 37, 116, 147, 50, 130, 30, 21, 183, 63, 121, 198, 96, 48, 156, 89, 57, 185, 76, 162, 192, 54, 187, 70, 190, 81, 94, 105, 61, 196, 114, 10, 90, 129, 127, 80, 182, 153, 14, 2, 20, 74, 17


# Solution checker

Every solution was validated in the program as described above. The best solutions of all methods in the table on both instances were also pasted into column F of a copy of the solution checker (by a script, `scripts/checker.py`, which opens the copy in Numbers and reads the total from cell K2).

# Source code

<https://github.com/ZiarnoM/evolutionary-computation>

The new methods are in `src/methods/hea.cpp`. The common code is in `src/core` and the experiment is in `src/main.cpp`. Plots and tables are made by the Python scripts in `scripts`.

# Conclusions

Within the same time budget (~1023 ms on TSPA and ~783 ms on TSPB), **HEA with Operator 1 (`hea_op1_ls`)** achieved the best average objective value on both instances, improving over **MSLS** and slightly outperforming **ILS** in consistency and mean quality:

- **Comparison with MSLS and ILS:** On TSPA, `hea_op1_ls` reached an average of **71563.4** (best **71484**, worst **71764**), outperforming both **ILS** (**71788.4**, best **71497**, worst **72451**) and **MSLS** (**73648.3**, best **73168**). On TSPB, `hea_op1_ls` again achieved the lowest average (**48402.2**) and tightest range (**48213** – **48625**), slightly ahead of ILS on average (**48421.1**), though ILS still found the single best solution on that instance (**48150**).
- **Operator 1 vs. Operator 2 (with LS):** Preserving only common subpaths and edges while filling the rest randomly (`hea_op1_ls`) clearly outperformed filtering a single parent and repairing with weighted 2-regret (`hea_op2_ls`), beating it by **1000.5** on average on TSPA (**71563.4** vs. **72563.9**) and **560.1** on TSPB (**48402.2** vs. **48962.3**). In addition to giving better solutions, `hea_op1_ls` completed substantially more iterations within the same time limit (**3383.3** vs. **2265.7** on TSPA; **2454.9** vs. **1857.4** on TSPB). The greedy repair heuristic in Operator 2 is both slower per iteration and more prone to locking the population into one parent's traversal order and direction, reducing effective diversification.
- **Effect of local search after recombination:** Removing local search after Operator 2 (`hea_op2_no_ls`) allowed many more iterations in the same time budget (**3951.8** vs. **2265.7** on TSPA; **3132.1** vs. **1857.4** on TSPB), but still produced worse results on both instances (**72787.1** vs. **72563.9** on TSPA; **49344.1** vs. **48962.3** on TSPB). This shows that the greedy repair heuristic alone cannot replace move-list steepest descent for refining offspring into competitive local optima.