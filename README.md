# Distributed-memory trapezoidal integration (MPI)

Numerical integration of $f(x)=4/(1+x^2)$ over $[0,1]$ in C. The analytical result is $\pi$. The project measures how distributed-memory parallelization changes runtime as the number of trapezoids and MPI processes increase.

## Algorithm

The composite trapezoidal rule with $h=1/N$ is

$$I_N=h\left[\frac{f(0)+f(1)}{2}+\sum_{k=1}^{N-1}f(kh)\right].$$

Rank 0 computes the serial reference, partitions the $N$ intervals into contiguous blocks, and sends each worker its endpoints. Each rank integrates its own block using the trapezoidal rule. Rank 0 collects and sums the partial integrals using blocking `MPI_Send` and `MPI_Recv`. Adjacent blocks share endpoints, but their half-weights combine correctly. The first $N\bmod p$ ranks receive one extra interval.

```mermaid
flowchart TD
  A[Rank 0: serial reference and partition] --> B[Rank 0: local integral]
  A --> C[Rank 1: local integral]
  A --> D[Other ranks: local integrals]
  B --> E[Rank 0: sum partial integrals]
  C --> E
  D --> E
```

## Experimental results

![Speedup versus process count](graphs/speedup.png)

| Intervals | Processes | Serial time | Parallel time | Speedup |
|---:|---:|---:|---:|---:|
| 100,000,000 | 4 | 1.040 s | 0.261 s | 3.99× |
| 100,000,000 | 8 | 1.041 s | 0.132 s | 7.89× |
| 100,000,000 | 12 | 1.040 s | 0.093 s | 11.23× |

For the smallest workload (1,000 intervals), message passing overwhelms useful computation. For the largest workload, 12 processes reach about 94% parallel efficiency. The drop at five processes is retained in the data; placement, communication and scheduling are possible contributors, but the original output does not establish a cause.

![Runtime by workload](graphs/runtime.png)

The 12-process, 100-million-interval result was 3.141592653589708, differing from its serial reference by about $5.17\times10^{-13}$. Timing includes distribution, local integration and collection after an MPI barrier. There is one recorded observation per configuration (27 total), not a repeated-trial estimate; small timings are sensitive to noise. The `reported_speedup` column preserves the original rounded values, while plots use the recorded time ratio.

## Build and run

```bash
mpicc -O2 -Wall -Wextra integral.c -lm -o integral
mpiexec -np 4 ./integral 1000000
```

`benchmark.sh` is a new convenience script for rerunning the tested configurations (requires sufficient allocated MPI slots). It uses `-O2`; the original compiler flags were not recorded in the supplied archive, so absolute times need not match. The original source is unchanged; pass a positive interval count.

## Files

- `integral.c` — original numerical implementation.
- `results/original_output.txt` — original terminal results; `results/benchmark.csv` is parsed from this file.
- `results/summary.csv` — derived metrics.
- `graphs/` — speedup, runtime and efficiency plots.

Regenerate the archived figures from the repository root with `python3 plot_results.py`.
