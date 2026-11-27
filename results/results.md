# Experimental Results and Observations

## 1. Introduction

This document contains the experimental results and observations obtained from analyzing cache coherence protocols, false sharing, and NUMA memory access performance.

All values below are copied from the actual program outputs (see `screenshots/`). Configurations that were not run are marked **Not run** rather than estimated.

**Test environment**

- OS: Ubuntu on WSL2 (Windows Subsystem for Linux)
- Compiler: GCC 15.2.0 (`gcc -O2 ... -fopenmp`)
- Python: 3.14.4
- OpenMP: verified working
- Hardware (`numactl --hardware`): 1 NUMA node (node 0), 16 logical CPUs (0-15), 15873 MB RAM, node distance 0->0 = 10

## 2. Cache Coherence Protocol Simulation

**Program:** `coherence_sim.py` (run as `python3 coherence_sim.py 1000`)

The simulation models two cores alternately reading and writing the same cache line (adjacent layout), and a padded layout where each core uses its own line. Protocols compared: MSI, MESI, MOESI.

### State trace (first 2 iterations, adjacent layout)

| Protocol | Observed Cache States (core, op -> C0, C1) | Observations |
|---|---|---|
| MSI | core0 R -> S,I; core0 W -> M,I; core1 R -> S,S; core1 W -> I,M; (repeats) | Every read of a line first loaded is `S`, so every write needs a BusUpgr to gain ownership. The dirty line is written back each time the other core reads it. |
| MESI | core0 R -> **E**,I; core0 W -> M,I; core1 R -> S,S; core1 W -> I,M; (repeats) | The first read gets `E` (no other sharer), so the first write is a silent E->M with no bus transaction. After that, behaviour matches MSI. |
| MOESI | core0 R -> E,I; core0 W -> M,I; core1 R -> **O**,S; core1 W -> I,M; core0 R -> S,**O**; core0 W -> M,I; ... | When the other core reads a Modified line, the owner moves to `O` and supplies the data cache-to-cache. The dirty line is not written back to memory. |

### Totals for 1000 iterations

| Layout | Protocol | Bus Transactions | BusRd | BusRdX | BusUpgr | Invalidations | Writeback | C2C | Silent E->M |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| adjacent | MSI | 4000 | 2000 | 0 | 2000 | 1999 | 1999 | 0 | 0 |
| adjacent | MESI | 3999 | 2000 | 0 | 1999 | 1999 | 1999 | 0 | 1 |
| adjacent | MOESI | 3999 | 2000 | 0 | 1999 | 1999 | 0 | 1999 | 1 |
| padded | MSI | 4 | 2 | 0 | 2 | 0 | 0 | 0 | 0 |
| padded | MESI | 2 | 2 | 0 | 0 | 0 | 0 | 0 | 2 |
| padded | MOESI | 2 | 2 | 0 | 0 | 0 | 0 | 0 | 2 |

## 3. False Sharing Experiment

**Program:** `false_sharing.c`
**Commands:** `OMP_NUM_THREADS=2 ./false_sharing adjacent` and `OMP_NUM_THREADS=2 ./false_sharing padded`

### Results

| Number of Threads | Adjacent Time (seconds) | Padded Time (seconds) | Correctness |
|---:|---:|---:|---|
| 1 | Not run | Not run | Not run |
| 2 | 0.0156 | 0.0136 | Total = 100000000 for both layouts (identical) |
| 4 | Not run | Not run | Not run |

### Observations

- Adjacent counters (2 threads): 0.0156 s.
- Padded counters (2 threads): 0.0136 s.
- Padded was faster by about 0.0020 s (roughly 13%), but this is a very small gap.
- Both layouts produced the same total (100000000), so the result is consistent between them.
- Only the 2-thread case was run, so the effect of increasing thread count cannot be reported from these results.
- The times are in the millisecond range for 100 million increments. With real false sharing on a shared cache line this would normally take far longer, so the compiler at `-O2` has likely kept the counters in registers. That would hide the false-sharing effect. The 0.002 s difference may be measurement noise rather than a real cache-line effect. This was not verified against the source or by re-running at lower optimization.

## 4. NUMA Memory Access Sweep

**Program:** `numa_sweep.c`
**Command:** `OMP_NUM_THREADS=2 numactl --cpunodebind=0 --membind=0 ./numa_sweep`

### Results

| Memory Size (MB) | Number of Threads | Execution Time (seconds) |
|---:|---:|---:|
| 512 | 2 | 0.1093 |
| 512 | Other thread counts | Not run |

Reported sum: 33554432.

### Observations

- The 512 MB sweep with 2 threads, bound to node 0 for both CPU and memory, took 0.1093 s.
- Only one thread configuration was run, so scaling across thread counts cannot be compared.

## 5. Combined Performance Comparison

**Program:** `compare_numa.c`

The output of this program contains only the memory-sweep measurement. It did not print a false-sharing table, so those cells are left as not measured here.

### False Sharing Results

| Threads | Layout | Total Counter Value | Execution Time (seconds) |
|---:|---|---:|---:|
| 1 | Adjacent | Not run | Not run |
| 1 | Padded | Not run | Not run |
| 2 | Adjacent | Not reported by `compare_numa` (see Section 3: 100000000, 0.0156 s) | Not reported by `compare_numa` |
| 2 | Padded | Not reported by `compare_numa` (see Section 3: 100000000, 0.0136 s) | Not reported by `compare_numa` |
| 4 | Adjacent | Not run | Not run |
| 4 | Padded | Not run | Not run |

### NUMA Memory Sweep Results

| Run | Number of Threads | Memory Size (MB) | Sum | Execution Time (seconds) |
|---|---:|---:|---:|---:|
| With `numactl --cpunodebind=0 --membind=0` | 2 | 256 | 4194304 | 0.0124 |
| Without `numactl` | 2 | 256 | 4194304 | 0.0127 |

Note: `compare_numa` used a 256 MB buffer, not 512 MB as in `numa_sweep`, so its time is not directly comparable to Section 4. The 1-thread case was not run.

## 6. Performance Analysis

1. **Cache-line state transitions.**
   - MSI needs a BusUpgr on every write after a read, giving 4000 bus transactions per 1000 iterations in the adjacent layout.
   - MESI removes one transaction (3999) through a single silent E->M upgrade, because the first read finds no other sharer.
   - MOESI has the same transaction count as MESI (3999), but it replaces 1999 memory writebacks with 1999 cache-to-cache transfers through the `O` state.
   - Invalidations were 1999 for all three protocols in the adjacent layout.
2. **Adjacent vs padded counters.**
   - In the simulator, padding cut bus traffic from about 4000 to 4 (MSI) and from 3999 to 2 (MESI/MOESI), with zero invalidations and writebacks.
   - On the real machine, 2 threads ran in 0.0156 s (adjacent) vs 0.0136 s (padded). This gap is too small to confirm false sharing, for the likely reason given in Section 3.
3. **Effect of increasing threads.** Only 2 threads were measured for false sharing, so no thread-scaling conclusion can be drawn.
4. **Memory sweep under different thread configurations.** Only 2 threads were measured (0.1093 s for 512 MB in `numa_sweep`; 0.0124 s for 256 MB in `compare_numa`). No comparison across thread counts is available.
5. **NUMA nodes.** `numactl --hardware` reports 1 node (node 0) with all 16 CPUs and a distance of 10 to itself. The system does not expose multiple NUMA nodes, so local vs remote access cannot be compared. The `compare_numa` runs with and without `numactl` were 0.0124 s and 0.0127 s, which is expected because both use the same single node.

## 7. Conclusion

The coherence simulation clearly shows the differences between the protocols. MESI saves a bus upgrade through the Exclusive state, and MOESI avoids memory writebacks by keeping dirty data in the Owned state and forwarding it cache-to-cache. Padding removes essentially all coherence traffic in the simulated model.

The hardware experiments were limited. False sharing was measured only at 2 threads and showed a small difference (0.0156 s vs 0.0136 s) that is not strong evidence of false sharing, possibly because of compiler optimization. The NUMA tests ran on a single-node WSL2 system, so local and remote memory access could not be compared. Results for 1 and 4 threads were not collected.

**Limitation:** The test machine exposes only one NUMA node (WSL2 virtualization), so NUMA-specific comparisons are not supported by this hardware. No values in this report are estimated.
