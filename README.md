# Traveling Salesman Problem

This repository contains both a serial and two parallel implementations of
the [Traveling Salesman Problem](https://en.wikipedia.org/wiki/Traveling_salesman_problem):

- Serial Implementation, implemented in the [serial/](serial) directory.
- Parallel Implementation using [OpenMP](https://www.openmp.org/), implemented in the [openmp/](openmp) directory.
- Parallel Implementation using [MPI](https://www.open-mpi.org/), implemented in the [mpi/](mpi) directory.

## Compile Instructions

```bash
make tsp_ser # Compile serial version
```

or

```bash
make tsp_omp # Compile omp version
```

or

```bash
make tsp_mpi # Compile mpi version
```

## Run Instructions

```bash
./tsp <input_file> <max-value>
```

Where `max-value` is the maximum length of the path to be considered.

## Input File Format

The input file should be a text file with the following format:

```
<Number of cities>, <Number of edges>
<City 1>, <City 2>, <Distance>
<City 1>, <City 2>, <Distance>
...
```

## Output File Format

The output file will be a text file with the following format:

```
<Minimum distance>
<City 1>, <City 2>, <City 3>, ..., <City n>
```
## Serial Benchmarks

| Instance                                     | Time (s)         |
|:---------------------------------------------|-----------------:|
| [gen20-5000.in](tests/input/gen20-5000.in)   | 54.8s            |
| [gen22-25000.in](tests/input/gen22-25000.in) | 88.8s            |
| [gen24-50000.in](tests/input/gen24-50000.in) | 29.6s            |
| [gen26-50000.in](tests/input/gen26-50000.in) | 50.3s            |
| [gen30-5000.in](tests/input/gen30-5000.in)   | 169.8s           |

## OpenMP Speedups

| Instance                                     |   1 Thread |   2 Threads |   4 Threads |   8 Threads |
|:---------------------------------------------|-----------:|------------:|------------:|------------:|
| [gen20-5000.in](tests/input/gen20-5000.in)   |       1.61 |        2.83 |        4.76 |        4.26 |
| [gen22-25000.in](tests/input/gen22-25000.in) |       1.77 |        2.94 |        4.74 |        3.41 |
| [gen24-50000.in](tests/input/gen24-50000.in) |       1.73 |        4.45 |        7.52 |        8.07 |
| [gen26-50000.in](tests/input/gen26-50000.in) |       1.3  |        2.31 |        3.88 |        3.84 |
| [gen30-5000.in](tests/input/gen30-5000.in)   |       0.77 |        1.62 |        3.4  |        3.97 |

## MPI Speedups

| Instance                                     |   1 Task   |   2 Tasks   |   4 Tasks   |   8 Tasks   | 16 Tasks | 32 Tasks | 64 Tasks |
|:---------------------------------------------|-----------:|------------:|------------:|------------:|---------:|---------:|---------:|
| [gen20-5000.in](tests/input/gen20-5000.in)   |           -|            -|            -|            -|         -|         -|         -|
| [gen22-25000.in](tests/input/gen22-25000.in) |           -|            -|            -|            -|         -|         -|         -|
| [gen24-50000.in](tests/input/gen24-50000.in) |           -|            -|            -|            -|         -|         -|         -|
| [gen26-50000.in](tests/input/gen26-50000.in) |           -|            -|            -|            -|         -|         -|         -|
| [gen30-5000.in](tests/input/gen30-5000.in)   |           -|            -|            -|            -|         -|         -|         -|