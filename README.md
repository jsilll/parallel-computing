# Traveling Salesman Problem

This repository contains both a serial and two parallel implementations of
the [Traveling Salesman Problem](https://en.wikipedia.org/wiki/Traveling_salesman_problem):

- Serial Implementation, implemented in the [serial/](serial) directory.
- Parallel Implementation using [OpenMP](https://www.openmp.org/), implemented in the [openmp/](openmp) directory.
- Parallel Implementation using [MPI](https://www.open-mpi.org/), implemented in the [mpi/](mpi) directory.

## Compile Instructions

```bash
make tsp_serial
```

or

```bash
make tsp_omp
```

or

```bash
make tsp_mpi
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

## Benchmarks

| Test                                         | [Serial](serial) | [OpenMP](openmp) 4 Cores | [OpenMP](openmp) 12 Cores | [MPI](mpi) |
|----------------------------------------------|------------------|--------------------------|---------------------------|------------|
| [ex1](tests/input/ex1-20.in)                 | 0.0s             | 0.0s                     | 0.0s                      |            |
| [ex2](tests/input/ex2-40.in)                 | 0.0s             | 0.0s                     | 0.0s                      |            |
| [gen10](tests/input/gen10-20.in)             | 0.0s             | 0.0s                     | 0.0s                      |            |            
| [gen15](tests/input/gen15-25.in)             | 0.1s             | 0.0s                     | 0.0s                      |            |
| [gen19](tests/input/gen19-23.in)             | 1.7s             | 0.3s                     | 0.2s                      |            |
| [gen20](tests/input/gen20-5000.in)           | 54.8s            | 11.1s                    | 6.0s                      |            |
| [gen22](tests/input/gen22-25000.in)          | 88.8s            | 17.0s                    | 12.8s                     |            |
| [gen24](tests/input/gen24-50000.in)          | 29.6s            | 3.3s                     | 2.3s                      |            |
| [gen26](tests/input/gen26-50000.in)          | 50.3s            | 11.1s                    | 7.0s                      |            |
| [gen30](tests/input/gen30-5000.in)           | 169.8s           | 44.7s                    | 20.6s                     |            |