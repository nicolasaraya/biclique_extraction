# Identification and extraction of Bicliques using MinHash and Prefix Tree

![Biclique](https://upload.wikimedia.org/wikipedia/commons/thumb/f/f3/Biclique_K_3_3.svg/2381px-Biclique_K_3_3.svg.png)

## Usage


## Compile

```bash
make
```
Flags:
* `-Dparallel` : enable parallelism
* `-DBITS32` : compile with 32 bits 
* `-DNUM_THREADS=value` : set number of threads
    

## Execute


```bash
./biclique_extractor params
```

## Parameters

* `--file`: file in `bin` or `txt`
* `--numSignature`: number of Min hashes
* `--minClusterSize`: minimum number of nodes in each cluster
* `--bicliqueSize`: minimum number of SxC per biclique 
* `--minAdyNodes`: minimum number of adyancy nodes per node to make cluster
* `--bsDecrease`: discount factor 
* `--shingleSize`: shingle size value
* `--selfLoop`: flag for selfloops
* `--threshold`: minimum bicliques founded per iteration
* `--debug`: debug flag
* `--iterations`: number of iterations
* `--useDelta`: set 1 to sae using delta16
* `--saveBin`: set 1 to save the result in binary, on by default
* `--saveTxt`: set 1 to save the result in txt, off by default
* `--optimize`: set 1 to run with optimized params, off by default
* `--seed`: seed for the MinHash functions (`N >= 0`); with the same seed and input the output files are identical. Default `-1` seeds from the clock, as before
* `--threads`: number of threads, default `1`; the output does not depend on it
* `--profile`: `balanced` (default), `communities` or `compression`; see *Profiles*. A profile only sets the options below that are not given on the command line
* `--lowerBound`: degree percentile of the first `minAdyNodes` (default 80)
* `--decreaseFactor`: factor applied to `minAdyNodes` when it is lowered (default 0.8)
* `--decreaseRule`: when `minAdyNodes` is lowered: `weak` (default, after an iteration that found fewer bicliques than 0.8 x the average per iteration) or `always` (after every iteration)
* `--floorPercentile`: degree percentile below which `minAdyNodes` never goes; reaching it ends the extraction (default 10)


Execution example 
```bash
bash run.sh
```

## Branch `parallel-extract`

Multi-threaded extraction with `--threads N`. The output files are identical for every `N`
(and identical to branch `fixed-seed`, i.e. `main` plus `--seed`, with the same seed). It also contains `--seed` (branch `fixed-seed`)
and the single-thread speedups of branch `main-opt`, which the serial path uses too.

Threads come from a small task manager in standard C++ (`Utils/TaskMgr.hpp`: `submit` routines,
then `run` blocks until all are done; no OpenMP).

What runs in parallel when `N > 1`:

* **Shingles**: nodes are split in ranges; each signature only reads its own node.
* **Cluster tries**: the recursion over signature columns is replayed first and the leaf clusters
  are collected in the order the serial code would extract them. Their tries are then built in
  parallel, largest cluster first. Each cluster only touches its own nodes. Finally the bicliques
  are written serially in the original order (counters, removal of extracted edges, output), so
  the files do not depend on the thread schedule.
* **Inside big clusters** (1000 nodes or more): neighbour frequencies are counted in parallel into
  a dense array indexed by vertex id (unless ids are too sparse), every node is sorted in
  parallel, and the trie is built per root in parallel: nodes are grouped by their first
  neighbour, roots are created in order of first appearance (same forest order as the serial
  code) and each tree is filled by one task.
* **Node restore** and the degree statistics of each iteration, per range of nodes, added up in
  range order.

Measured on `cnr-2000-hc` (Intel Xeon Gold 5118, `--seed 42`, output files with the same md5
for every thread count):

| Build | Threads | Extraction loop |
|---|---|---|
| `fixed-seed` (`main` + `--seed`) | 1 | 3.07-3.38 s |
| `parallel-extract` | 1 | 1.66-1.79 s |
| `parallel-extract` | 4 | 0.87-0.88 s |
| `parallel-extract` | 8 | 0.72-0.77 s |

Reading the input and writing the outputs are not included and are still serial (about 0.8 s
more on this graph with a text input). With 8 threads the remaining time is mostly the largest
cluster of each iteration, the serial collection of clusters and the serial writing of bicliques.

The new timers `par_collect`, `par_tries` and `par_write` report those three phases when
`N > 1`.

## Profiles

With `--adaptive 1` (the default) the extraction starts with the nodes whose degree is above a
percentile of the degree distribution (`minAdyNodes`) and lowers that threshold between
iterations. The profiles only change where the search starts, how and when the threshold is
lowered, and how low it can go, all as percentiles of the input graph:

| Profile | `--lowerBound` | `--decreaseFactor` | `--decreaseRule` | `--floorPercentile` | Use |
|---|---|---|---|---|---|
| `balanced` (default) | 80 | 0.8 | `weak` | 10 | the adaptive parameters of `main` |
| `communities` | 95 | 0.5 | `always` | 60 | large bicliques, fast: a few iterations over the high and middle degrees |
| `compression` | 95 | 0.5 | `always` | 10 | smallest output: starts with the largest bicliques and goes down to small degrees |

* With `weak`, each threshold is used for about two iterations and the second one removes few
  edges. With `always` the threshold halves every iteration (35, 17, 8, 4, 2 on `cnr-2000-hc`):
  `communities` stops after two iterations, when it reaches the 60th percentile, and
  `compression` after five.
* On `cnr-2000-hc`, a larger `--decreaseFactor` (0.6-0.8) gave more iterations, more time and
  no gain: a slightly larger output for `compression` and the same edges in large bicliques for
  `communities`. Starting at a higher percentile (90-95) with only one iteration found fewer
  large bicliques than the 80th: they are large because many nodes share their neighbours.

Measured on `cnr-2000-hc` (AMD EPYC 9754, shared host so times vary between runs, 8 threads, seeds 42, 7 and 123). Each profile gives
the same output files on `main-opt` and `parallel-extract`. Size is (`_compressed.bin` +
`_bicliques.bin`) x 8 / original edges; *A^2* is the squaring of the output with the
`portable-opts-main` multiplication of `BicliqueMultiplication`.

| Profile | Extraction loop | Bits per edge | Bicliques | Bicliques with S*C >= 1000 | A^2 |
|---|---|---|---|---|---|
| `main` (+ `--seed`, 1 thread) | 1.50-1.59 s | 17.79-17.81 | 14.5-14.9 k | 299-317 | 0.29-0.31 s |
| `balanced` | 0.50-0.61 s | 17.79-17.81 (same files as `main`) | 14.5-14.9 k | 299-317 | 0.29-0.33 s |
| `communities` | 0.25-0.28 s | 18.41-18.46 | 8.2-8.4 k | 308-334 | 0.26-0.29 s |
| `compression` | 1.21-1.40 s | 15.71-15.73 | 43.9-44.5 k | 337-355 | 0.51-0.62 s |

`communities` finds more large bicliques than `balanced` in about half the time; `compression`
lowers the size by 12 % in about twice the time. More compression did not make A^2 faster: it
depends on the number and size of the bicliques, and `compression` adds many small ones.

## References

Hernández, C., & Navarro, G. (2014). Compressed representations for web and social graphs. Knowledge and information systems, 40(2), 279-313.
