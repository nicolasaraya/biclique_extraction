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

## Branch `fixed-seed`

The extraction was not reproducible: `Shingle` calls `srand(time(NULL))` every time the
signatures are computed (once per iteration), so two runs on the same input give different
bicliques. This branch adds `--seed N`:

* `N >= 0`: `srand(N)` is called once at start-up and `Shingle` no longer reseeds, so the same
  seed and input give byte-identical `_compressed.bin` and `_bicliques.bin`.
* `N = -1` (default): unchanged behavior.

Note: with the clock seed, iterations that start within the same second reuse the same hash
functions; with `--seed`, every iteration draws new ones. A seeded run therefore does not
reproduce any particular unseeded run.

Checked on `cnr-2000-hc`: three runs with `--seed 42` give the same md5 for both output files;
`--seed 7` and unseeded runs give different files.

## Branch `main-opt`

Single-thread speedups of `main` that keep the output identical (same `_compressed.bin` and
`_bicliques.bin`); they need no option. The branch also contains `--seed` (branch `fixed-seed`)
and the profiles described below.

* **Sort by frequency with one lookup per neighbour** (`Node::sortByFrecuencyAndCache`). Before
  building a cluster trie, every node sorts its neighbours by frequency and moves the rare ones to
  the cache. The comparator looked up both frequencies in an `unordered_map` on every comparison.
  Now each frequency is looked up once, `(frequency, id)` pairs are sorted and the cache step reads
  the same pairs. The comparator is a total order (frequency descending, then id ascending), so
  the sorted vector is the same.
* **Frequency count with one lookup per edge** (`++map[id]` instead of `find` + `operator[]`), with
  `reserve` for the number of edges of the cluster.
* **Trie indices**: `find_in_Forest` uses a vertex -> root map instead of a linear scan, and a node
  with 16 or more children keeps a vertex -> child map. A root or a child is only created when none
  exists for that vertex, so the index finds the same node as the scan.

Checked on `cnr-2000-hc` with the `--seed` option of branch `fixed-seed` added to both builds
(Intel Xeon Gold 5118, 1 thread): the output files have the same md5 as `main` + `--seed` for
seeds 42 and 7, and the extraction loop takes 1.63-1.83 s instead of 3.07-3.38 s (about 1.8x).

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

Measured on `cnr-2000-hc` (AMD EPYC 9754, 1 thread, seeds 42, 7 and 123). Each profile gives
the same output files on `main-opt` and `parallel-extract`. Size is (`_compressed.bin` +
`_bicliques.bin`) x 8 / original edges; *A^2* is the squaring of the output with the
`portable-opts-main` multiplication of `BicliqueMultiplication`.

| Profile | Extraction loop | Bits per edge | Bicliques | Bicliques with S*C >= 1000 | A^2 |
|---|---|---|---|---|---|
| `main` (+ `--seed`) | 1.39-1.56 s | 17.79-17.81 | 14.5-14.9 k | 299-317 | 0.29-0.34 s |
| `balanced` | 1.05-1.12 s | 17.79-17.81 (same files as `main`) | 14.5-14.9 k | 299-317 | 0.29-0.31 s |
| `communities` | 0.26-0.27 s | 24.3-24.7 | 774-824 | 224-235 | 0.54-0.59 s |
| `compression` | 2.13-2.27 s | 15.96-16.00 | 52.5-52.7 k | 309-314 | 0.54-0.57 s |

More compression did not make A^2 faster: it depends on the number and size of the bicliques,
and `compression` adds many small ones.

## References

Hernández, C., & Navarro, G. (2014). Compressed representations for web and social graphs. Knowledge and information systems, 40(2), 279-313.
