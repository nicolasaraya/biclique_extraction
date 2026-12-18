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
* `--extractDuplicates`: set 1 to extract, before the first iteration, every group of nodes with the same adjacency list as one biclique (off by default)
* `--minS`, `--minC`: only write bicliques with at least this many nodes in S / in C (default 0)
* `--adaptiveMode`: `0` (default) lowers `minAdyNodes` after an iteration that found fewer bicliques than 0.8 x the average; `1` lowers it after every iteration
* `--decreaseFactor`: factor applied to `minAdyNodes` when it is lowered (default 0.8)
* `--stopGain`: stop after an iteration (not the first) that removed less than this % of the original edges (default 0: off)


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

The adaptive parameters can be tuned for two different uses: finding the large bicliques
quickly (communities), or getting the smallest output at the cost of time (compression).

| Profile | Options | Use |
|---|---|---|
| `balanced` (default) | none: the adaptive parameters of `main` | general use |
| `communities` | `--maxIterations 1 --minS 10 --minC 10 --extractDuplicates 1` | large bicliques, fast; size does not matter |
| `compression` | `--adaptiveMode 1 --maxIterations 20 --stopGain 0.5 --extractDuplicates 1` | smallest output, slower |

* `--extractDuplicates` finds the nodes with identical adjacency lists with one hash per list, a
  sort by (degree, hash) and an equality check, and writes each group as a biclique
  (S = the nodes, C = the list) when it saves space (S*C > S+C+2).
* With `--adaptiveMode 0`, each `minAdyNodes` value is used for two iterations, and the second
  one removes few edges. Mode `1` lowers it every iteration and reaches lower degrees.

Measured on `cnr-2000-hc` (AMD EPYC 9754, 8 threads, seeds 42, 7 and 123). Each profile gives
the same output files on `main-opt` and `parallel-extract`. Size is (`_compressed.bin` +
`_bicliques.bin`) x 8 / original edges; *A^2* is the squaring of the output with the
`portable-opts-main` multiplication of `BicliqueMultiplication`.

| Profile | Extraction loop | Bits per edge | Bicliques | Bicliques with S*C >= 1000 | A^2 |
|---|---|---|---|---|---|
| `main` (+ `--seed`, 1 thread) | 1.39-1.56 s | 17.79-17.81 | 14.5-14.9 k | 299-317 | 0.29-0.34 s |
| `balanced` | 0.41-0.42 s | 17.79-17.81 (same files as `main`) | 14.5-14.9 k | 299-317 | 0.30-0.33 s |
| `communities` | 0.13-0.14 s | 24.3-24.7 | 774-824 | 224-235 | 0.54-0.58 s |
| `compression` | 1.28-1.42 s | 15.96-16.00 | 52.5-52.7 k | 309-314 | 0.53-0.60 s |

More compression did not make A^2 faster: it depends on the number and size of the bicliques,
and `compression` adds many small ones.

## References

Hernández, C., & Navarro, G. (2014). Compressed representations for web and social graphs. Knowledge and information systems, 40(2), 279-313.
