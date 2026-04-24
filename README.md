# User Manual — Lake Mburo National Park Simulation
## NANKYA ZAHARAH S23B23/082

---

### What This Program Does
This is a **trace-driven discrete-event simulator** of the single-server queue at the
Lake Mburo National Park entry booth. It reads pre-generated trace files for car
inter-arrival times and service times, then simulates 10,000 cars passing through
the booth, measuring queueing delays under different workload conditions.

---

### Files in This Package

```
lake_mburo_sim/
├── src/
│   ├── generate_traces.cpp   ← Generates arrival + service time trace files
│   └── simulator.cpp         ← Main discrete-event simulator
├── traces/                   ← Auto-generated trace files (8 total)
├── results/
│   └── results.csv           ← Auto-generated results table
├── graphs/                   ← Auto-generated plots (notebook only)
├── notebook/
│   └── simulation_notebook.ipynb  ← All-in-one notebook runner + graphs
└── run_all.sh                ← One-command full experiment runner
```

---

### Requirements
- **Compiler:** g++ (GCC 7+) or any C++11-compliant compiler
- **OS:** Linux, macOS, or Windows (WSL/MinGW)
- **Python 3** (optional, for formatted summary table in run_all.sh)

---

### How to Compile

```bash
cd lake_mburo_sim/src

# Step 1: Compile the trace generator
g++ -O2 -o generate_traces generate_traces.cpp -lm

# Step 2: Compile the simulator
g++ -O2 -o simulator simulator.cpp -lm
```

---

### How to Run

#### Option A — Jupyter Notebook (Recommended)
The notebook (`notebook/simulation_notebook.ipynb`) is the easiest way to run the full experiment and see results with graphs. It handles compilation, trace generation, all 16 simulation runs, and produces publication-quality plots — all in one place.

**Step 1:** Open the notebook
```bash
cd lake_mburo_sim/notebook
jupyter notebook simulation_notebook.ipynb
```
Or open it directly in VS Code, JupyterLab, or Google Colab.

**Step 2:** Run cells in order

| Cell | What it does |
|------|--------------|
| Cell 1 | Installs Python packages (`matplotlib`, `pandas`, `numpy`, `seaborn`) |
| Cell 2 | Sets up paths — **update `PROJECT_ROOT` here if you moved the notebook** |
| Cell 3 | Compiles `generate_traces.cpp` and `simulator.cpp` using `g++` |
| Cell 4 | Generates all 8 trace files into `traces/` |
| Cell 5 | Runs all 16 simulation combinations and saves `results/results.csv` |
| Cell 6 | Loads results into a DataFrame and prints a formatted summary table |
| Cell 7+ | Generates graphs (Mean Wq vs λ, utilization plots, etc.) into `graphs/` |

**Requirements:** Python 3, Jupyter (`pip install notebook`), and `g++` must be on your PATH.

> **Windows users:** Install MinGW from https://www.mingw-w64.org/ and make sure `g++` is accessible from your terminal before running Cell 3.

---

#### Option B — Shell Script
```bash
bash run_all.sh
```
This generates all traces and runs all 16 simulation combinations.

#### Option C — Manual Step-by-Step

**Step 1:** Generate trace files
```bash
cd lake_mburo_sim/src
./generate_traces
```
This creates 8 files in `../traces/`:
- `arrivals_lambda_050.txt` through `arrivals_lambda_065.txt` (4 files)
- `service_deterministic.txt`, `service_exponential.txt`,
  `service_hyperexponential.txt`, `service_correlated_exp.txt` (4 files)

**Step 2:** Run the simulator for a specific combination
```bash
./simulator ../traces/arrivals_lambda_060.txt ../traces/service_exponential.txt
```

**Step 3 (optional):** Add `--verbose` to see per-car event log (first 20 cars):
```bash
./simulator ../traces/arrivals_lambda_060.txt ../traces/service_exponential.txt --verbose
```

---

### Output Explained

| Field             | Meaning                                          |
|-------------------|--------------------------------------------------|
| Mean Wq           | Average time a car spends waiting in queue (min) |
| Std Dev Wq        | Variability of queueing delay                    |
| Utilization (ρ)   | Fraction of time server is busy (0–1)            |
| Mean W            | Average total time in system (Wq + service time) |
| Mean Lq           | Time-average number of cars waiting in queue     |

Results are appended to `results/results.csv` automatically.

---

### Testing Environment
Testing was performed on:
- **Home machine:** Ubuntu 22.04, Intel Core i5, g++ 11.4.0
- All 16 simulation runs completed successfully
- Each run processes 10,000 cars in < 1 second

### What Works
- All 4 service time models generate correctly
- All 4 arrival rates (λ = 0.50 to 0.65) handled
- CSV output and console output both functional
- Verbose mode shows event-by-event trace

### Known Limitations
- Queue length (Lq) uses a simplified single-pass approximation
- No warm-up period is applied (first few observations may have transient bias)
- Correlated exponential uses a linear AR model on the uniform seed (rho ≈ 0.2)
