# Evolutionary Computation

Code for the Evolutionary Computation lab assignments. All assignments use the same
problem (select half of the nodes and build a cycle minimizing length plus node costs),
so the code is shared: `src/core` has the instance, distance matrix and objective,
`src/methods` has one file per method.

## Build

Needs CMake and a C++17 compiler.

```
cmake --preset release
cmake --build --preset release
./build/tests
```

The preset builds into `build/` with `-O2`. `compile_commands.json` is generated there.

## Run

```
./build/run --assignment 1
```

Without arguments it runs assignment 1. Data is read from `data/` and results go to
`results/assignmentN/`, independent of the working directory.

## Plots and tables

Python is only used for plots and tables:

```
python3 -m venv venv
venv/bin/pip install -r requirements.txt
venv/bin/python scripts/plot_best.py 1
venv/bin/python scripts/tables.py 1
```

The argument is the assignment number (default 1). Both scripts read
`results/assignmentN/` and write to `reports/assignmentN/`.

## Assignment 1: greedy heuristics

Methods: random solution, nearest neighbor adding only at the end of the path, nearest
neighbor adding at any position, greedy cycle. Each greedy method is started from every
node (200 runs), plus 200 random solutions.

Output in `results/assignment1/`:

- `summary.csv` - min, max, avg objective, start node of the best solution and time
  for each instance and method
- `runs.csv` - objective of every run
- `best/<instance>_<method>.txt` - best solution, one node index per line (can be
  pasted into column F of the solution checker)

`reports/assignment1/` has a plot of the best solution for each instance and method
and `tables.md` with the result tables. The report is `report.md`, the PDF is built with

```
cd reports/assignment1 && pandoc report.md -o report.pdf --pdf-engine=xelatex
```

## Assignment 2: greedy regret heuristics

```
./build/run --assignment 2
venv/bin/python scripts/plot_best.py 2
venv/bin/python scripts/plot_weights.py
venv/bin/python scripts/tables.py 2
```

Methods: 2-regret and weighted (2-regret + best change of the objective, equal weights),
each with nearest neighbor insertion at any position and with greedy cycle insertion. All
four are in `src/methods/regret.cpp`. The methods from assignment 1 are run again so the
tables include them. Besides the files described above, `results/assignment2/weights.csv`
has min, max and avg for regret weights from 0 to 1 (0 is plain greedy, 1 is pure regret),
plotted in `reports/assignment2/weights.png`.

## Assignment 3: Local search

```
./build/run --assignment 3
venv/bin/python scripts/plot_best.py 3
venv/bin/python scripts/tables.py 3
```
Methods: Local search - greedy and steepest, with initial solution random or based on
greedy heuristics, with intra-route moves of swapping nodes or edges

## Assignment 4: Candidate moves in Local Search

```
./build/run --assignment 4
venv/bin/python scripts/plot_best.py 4
venv/bin/python scripts/plot_candidate_sizes.py
venv/bin/python scripts/tables.py 4
```
Methods: Candidate moves for local search

`venv/bin/python scripts/checker.py N` pastes every best solution of assignment N into
column F of a copy of the solution checker, recalculates it in Numbers (macOS only) and
compares the result with `summary.csv`.

## Assignment 5: List of improving moves in local search

```
./build/run --assignment 5
venv/bin/python scripts/plot_best.py 5
venv/bin/python scripts/tables.py 5
venv/bin/python scripts/checker.py 5
```

Steepest local search (2-opt and node exchange, random start) with a list of improving
moves kept between iterations, in `src/methods/move_list.cpp`. The baseline steepest
search from assignment 3 and the 10 candidate moves from assignment 4 are run again for
comparison. Both were rewritten for this assignment so they don't rebuild the whole list
of moves in every iteration, and the candidate lists now use the distance only. The code
used in the reports of assignments 3 and 4 is under the tags `assignment-3` and
`assignment-4`.

## Assignment 6: Multiple start local search (MSLS) and iterated local search (ILS)

```
./build/run --assignment 6
venv/bin/python scripts/plot_best.py 6
venv/bin/python scripts/tables.py 6
```

Multiple start local search, and iterated local search with hybrid perturbation.
The new methods are in `src/methods/ils_msls.cpp`. The code uses the new improved
versions of local search, as in assignment 5.

## Assignment 7: Large neighborhood search (LNS)

```
./build/run --assignment 7
venv/bin/python scripts/plot_best.py 7
venv/bin/python scripts/tables.py 7
venv/bin/python scripts/checker.py 7
```

LNS with four destroy operators (random nodes, one subpath, 3-5 subpaths, nodes drawn with
probability depending on cost and edge lengths), with and without local search after the
repair, in `src/methods/lns.cpp`. The repair is the weighted nearest neighbor heuristic from
assignment 2. MSLS and ILS from assignment 6 are run again, because the average time of MSLS
is the time limit of the other methods. `results/assignment7/iterations.csv` has the number
of iterations of the main loop in every run.

## Assignment 8: Global convexity tests
```
./build/run --assignment 8
venv/bin/python scripts/plot_convexity.py
```

No new method added - testing global convexity by comparing similarity of 1000 local optimums
using 3 different measures: similarity to each other, similarity to best of 1000 optimums,
and similarity to best found solution so far (ILS).

## Assignment 9: Hybrid evolutionary algorithm (HEA)


```
./build/run --assignment 9
venv/bin/python scripts/plot_best.py 9
venv/bin/python scripts/tables.py 9
venv/bin/python scripts/checker.py 9
```

Steady-state hybrid evolutionary algorithm with an elite population of 20 unique local optima (no duplicate objective values) and uniform parent selection, in `src/methods/hea.cpp`. Two recombination operators are implemented: Operator 1 preserves common nodes and edges as maximal subpaths and fills the remaining tour randomly; Operator 2 filters one parent to nodes present in the other and repairs it with weighted 2-regret greedy cycle insertion (tested both with and without local search after recombination). MSLS and ILS are run again to set the shared time budget and provide direct comparison, and `results/assignment9/iterations.csv` records the number of main-loop iterations in every run.

