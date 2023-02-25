# Traveling Salesman Problem

This repository contains both a serial and two parallel implementations of the [Traveling Salesman Problem](https://en.wikipedia.org/wiki/Traveling_salesman_problem):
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

## Benchmarks (TODO)
|         Input File         |  [Serial](serial)  |  [OpenMP](openmp)  | [MPI](mpi) |
|----------------------------|--------------------|--------------------|------------|
| [input_1.txt](input_1.txt) |      0.000000      |      0.000000      |  0.000000  |
| [input_2.txt](input_2.txt) |      0.000000      |      0.000000      |  0.000000  |
| [input_3.txt](input_3.txt) |      0.000000      |      0.000000      |  0.000000  |
| [input_4.txt](input_4.txt) |      0.000000      |      0.000000      |  0.000000  |
| [input_5.txt](input_5.txt) |      0.000000      |      0.000000      |  0.000000  |
