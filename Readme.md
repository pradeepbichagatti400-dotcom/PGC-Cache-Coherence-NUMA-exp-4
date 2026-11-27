# Analyze Cache Coherence (MSI, MESI, MOESI) and NUMA Memory Access Performance

## 1. Overview

This project analyzes cache coherence protocols and NUMA (Non-Uniform Memory Access) memory performance in a multicore computing environment.

It focuses on understanding how cache coherence protocols maintain data consistency between processor caches and how false sharing and memory access patterns influence system performance.

The experiment covers three cache coherence protocols:

- MSI (Modified, Shared, Invalid)
- MESI (Modified, Exclusive, Shared, Invalid)
- MOESI (Modified, Owned, Exclusive, Shared, Invalid)

It also investigates false sharing and compares memory access performance under different thread configurations.

## 2. Objectives

- Study the MSI, MESI, and MOESI cache coherence protocols.
- Understand cache-line state transitions during read and write operations.
- Analyze the performance impact of false sharing.
- Compare adjacent and padded memory layouts.
- Study NUMA memory access performance.
- Compare execution time and correctness under different thread configurations.

## 3. Technologies Used

| Technology | Purpose |
|---|---|
| VMware Workstation Pro | Virtual machine environment |
| Ubuntu 22.04 | Operating system |
| GCC | C program compilation |
| Python 3 | Cache coherence simulation |
| OpenMP | Multithreaded programming |
| numactl | NUMA configuration and analysis |
| hwloc | Hardware topology inspection |

## 4. Project Structure

```text
PGC-Cache-Coherence-NUMA/
│
├── coherence_sim.py
├── false_sharing.c
├── numa_sweep.c
├── compare_numa.c
├── README.md
│
├── results/
│   └── results.md
│
└── screenshots/
```

## 5. Experimental Workflow

The following diagram illustrates the overall workflow of the experiment.

```mermaid
flowchart TD
    A["Start Experiment"] --> B["Set Up Ubuntu Environment"]
    B --> C["Cache Coherence Simulation"]
    C --> D["MSI, MESI and MOESI Analysis"]
    D --> E["False Sharing Experiment"]
    E --> F["Adjacent vs Padded Counters"]
    F --> G["NUMA Memory Sweep"]
    G --> H["Compare Memory Access Performance"]
    H --> I["Record Results and Observations"]
    I --> J["Analyze Performance"]
```

## 6. Experiments Performed

### Experiment 1: Cache Coherence Protocol Simulation

**File:** `coherence_sim.py`

This program simulates the three cache coherence protocols:

- MSI
- MESI
- MOESI

It demonstrates how cache-line states change when multiple processor cores perform read and write operations.

#### Cache Coherence States

| Protocol | States |
|---|---|
| MSI | Modified, Shared, Invalid |
| MESI | Modified, Exclusive, Shared, Invalid |
| MOESI | Modified, Owned, Exclusive, Shared, Invalid |

#### Basic Cache-Line State Diagram

The following simplified diagram illustrates common cache-line state transitions. Exact transitions depend on the protocol and operation.

```mermaid
stateDiagram-v2
    [*] --> Invalid
    Invalid --> Shared: Read miss
    Invalid --> Modified: Write miss
    Shared --> Modified: Write / Upgrade
    Modified --> Invalid: Another core requests ownership
    Shared --> Invalid: Another core obtains exclusive ownership
```

**Purpose:** Understand how cache coherence protocols maintain consistency when multiple processor cores access shared data.

### Experiment 2: False Sharing Analysis

**File:** `false_sharing.c`

This experiment analyzes false sharing using OpenMP threads.

False sharing occurs when multiple processor cores modify different variables that occupy the same cache line. Even though the variables are different, cache coherence activity can reduce performance.

Two memory layouts are compared:

**Adjacent Counters**

```text
Cache Line
+--------+--------+--------+--------+
| Core 0 | Core 1 | Core 2 | Core 3 |
+--------+--------+--------+--------+
```

**Padded Counters**

```text
Separate Cache Lines
+----------------+----------------+
|    Core 0      |     Core 1     |
+----------------+----------------+
|    Core 2      |     Core 3     |
+----------------+----------------+
```

The experiment compares execution time for adjacent and padded counters using different thread counts.

### Experiment 3: NUMA Memory Access Sweep

**File:** `numa_sweep.c`

This experiment measures memory access performance by accessing a memory buffer at regular cache-line intervals.

The program:

1. Allocates a memory buffer.
2. Initializes the allocated memory.
3. Performs multiple memory-sweep passes.
4. Uses OpenMP for parallel execution.
5. Measures and displays execution time.

**Purpose:** Observe how memory access performance changes with different memory sizes and thread configurations.

### Experiment 4: Combined Performance Comparison

**File:** `compare_numa.c`

This program combines the false-sharing and NUMA memory-sweep experiments.

It performs:

- Adjacent counter performance testing.
- Padded counter performance testing.
- Counter correctness verification.
- Memory-sweep performance testing.
- Execution-time comparison using different thread configurations.

## 7. Compilation and Execution

### Step 1: Install Required Packages

```bash
sudo apt update
sudo apt install build-essential python3 numactl hwloc
```

### Step 2: Compile the C Programs

```bash
gcc -O2 -fopenmp false_sharing.c -o false_sharing

gcc -O2 -fopenmp numa_sweep.c -o numa_sweep

gcc -O2 -fopenmp compare_numa.c -o compare_numa
```

### Step 3: Run the Experiments

**Cache Coherence Simulation**

```bash
python3 coherence_sim.py
```

**False Sharing Experiment**

```bash
./false_sharing
./false_sharing padded
```

**NUMA Memory Sweep**

```bash
./numa_sweep 512
```

**Combined Comparison**

```bash
./compare_numa
```

## 8. Performance Evaluation

The experiments evaluate performance using the following measurements:

| Experiment | Parameters Evaluated |
|---|---|
| Cache coherence | Protocol states and state transitions |
| False sharing | Thread count, memory layout, execution time |
| NUMA memory sweep | Memory size, thread count, execution time |
| Combined comparison | Counter correctness and execution time |

### Performance Comparison

Actual measured execution times will be recorded in `results/results.md`.

The following graph can be added after collecting experimental results:

```mermaid
xychart-beta
    title "Execution Time Comparison"
    x-axis ["1 Thread", "2 Threads", "4 Threads"]
    y-axis "Execution Time (seconds)" 0 --> 10
    bar [0, 0, 0]
```

**Note:** The graph above is a placeholder. Replace the values with actual measured results before using it for analysis.

## 9. Results and Observations

The experiment results, execution-time measurements, graphs, and observations are documented in:

`results/results.md`

Screenshots of program execution and experimental observations are stored in:

`screenshots/`

The results are used to analyze:

- Differences between MSI, MESI, and MOESI.
- Performance impact of false sharing.
- Differences between adjacent and padded counters.
- Memory access performance under different thread configurations.
- Scalability and execution-time variations.

## 10. Expected Learning Outcomes

After completing this experiment, the following concepts can be understood:

- Cache coherence mechanisms in multicore systems.
- MSI, MESI, and MOESI cache-line states.
- Cache-line state transitions.
- False sharing and its performance impact.
- NUMA memory access behavior.
- Multithreaded memory performance analysis.
- Execution-time comparison and scalability.

## 11. Important Note

Actual performance results depend on the processor architecture, available hardware resources, operating system, and virtual machine configuration.

A virtual machine may not expose multiple physical NUMA nodes. Therefore, local and remote NUMA memory access differences may be limited or unavailable in some environments.

All performance observations should be based on actual experimental measurements.

---

**Course:** Parallel and Grid Computing (PGC)  
**Experiment:** Analyze Cache Coherence (MSI, MESI, MOESI) and NUMA Memory Access Performance