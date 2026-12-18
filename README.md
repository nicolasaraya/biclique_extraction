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

## References

Hernández, C., & Navarro, G. (2014). Compressed representations for web and social graphs. Knowledge and information systems, 40(2), 279-313.
