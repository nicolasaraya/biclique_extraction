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
`_bicliques.bin`). No new options.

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

## References

Hernández, C., & Navarro, G. (2014). Compressed representations for web and social graphs. Knowledge and information systems, 40(2), 279-313.
