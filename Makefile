# Compiler
CC = g++
# CC = clang++

# Compiler flags
CFLAGS = -std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Werror

# Include Directories
INCLUDES = -I./include

# Main file
MAIN = main.cpp

# Default target
DEFAULT_EXEC = tsp

# Executables
EXEC_SERIAL = tsp_serial
EXEC_OMP = tsp_omp
EXEC_MPI = tsp_mpi

# Source files
SRCS_TSP = $(wildcard serial/*.cpp)
SRCS_OMP = $(wildcard openmp/*.cpp)
SRCS_MPI = $(wildcard mpi/*.cpp)

# Object files
OBJS_TSP = $(patsubst %.cpp, %.o, $(SRCS_TSP))
OBJS_OMP = $(patsubst %.cpp, %.o, $(SRCS_OMP))
OBJS_MPI = $(patsubst %.cpp, %.o, $(SRCS_MPI))

# Target (uncomment to switch between serial, openMP and MPI versions)
all: $(EXEC_SERIAL)
# all: $(EXEC_OMP)
# all: $(EXEC_MPI)

release: CFLAGS += -O3
release: all

debug: CFLAGS += -DDEBUG -g
debug: all

# Serial Executable
$(EXEC_SERIAL): $(OBJS_TSP)
	$(CC) $(CFLAGS) $(INCLUDES) -o $(EXEC_SERIAL) $(MAIN) $(SRCS_TSP)
	cp $(EXEC_SERIAL) $(DEFAULT_EXEC) 
$(OBJS_TSP): $(SRCS_TSP)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# OpenMP Executable
$(EXEC_OMP): $(OBJS_OMP)
	$(CC) $(CFLAGS) $(INCLUDES) -o $(EXEC_OMP) $(MAIN) $(SRCS_OMP)
	cp $(EXEC_OMP) $(DEFAULT_EXEC)
$(OBJS_OMP): $(SRCS_OMP)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# MPI Executable
$(EXEC_MPI): $(OBJS_MPI)
	$(CC) $(CFLAGS) $(INCLUDES) -o $(EXEC_MPI) $(MAIN) $(SRCS_MPI)
	cp $(EXEC_MPI) $(DEFAULT_EXEC)
$(OBJS_MPI): $(SRCS_MPI)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	-@rm *.o *.out $(EXEC) $(EXEC_SERIAL) $(EXEC_OMP) $(EXEC_MPI) serial/*.o openmp/*.o mpi/*.o 2>/dev/null || true