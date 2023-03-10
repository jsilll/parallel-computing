# Set the compiler to use with the COMP variable
ifeq ($(COMP),)
	CC = g++
else
	CC = $(COMP)
endif

# Compiler flags
CFLAGS = -std=c++17 -fopenmp -Wall -Wextra -Wpedantic -Werror

# Include Directories
INCLUDES = -I./include

# Main file
MAIN = main.cpp

# Default Executable
EXEC_DEF = tsp

# Executables
EXEC_OMP = tsp_omp
EXEC_MPI = tsp_mpi
EXEC_SER = tsp_ser

# Source files
SRCS_MPI = $(wildcard mpi/*.cpp)
SRCS_TSP = $(wildcard serial/*.cpp)
SRCS_OMP = $(wildcard openmp/*.cpp)

# Object files
OBJS_TSP = $(patsubst %.cpp, %.o, $(SRCS_TSP))
OBJS_OMP = $(patsubst %.cpp, %.o, $(SRCS_OMP))
OBJS_MPI = $(patsubst %.cpp, %.o, $(SRCS_MPI))

# Default Build
all: CFLAGS += -O3
all: $(EXEC_SER)
all: $(EXEC_DEF)

# Debug Build
debug: CFLAGS += -DDEBUG -g -O0
debug: $(EXEC_SER) 

# Default Executable
$(EXEC_DEF):
	@cp $(EXEC_SER) $(EXEC_DEF)

# Serial Executable
$(EXEC_SER): $(OBJS_TSP)
	$(CC) $(CFLAGS) $(INCLUDES) -o $(EXEC_SER)  $(MAIN) $(SRCS_TSP)
$(OBJS_TSP): $(SRCS_TSP)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# OpenMP Executable
$(EXEC_OMP): $(OBJS_OMP)
	$(CC) $(CFLAGS) $(INCLUDES) -o $(EXEC_OMP) $(MAIN) $(SRCS_OMP)
$(OBJS_OMP): $(SRCS_OMP)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# MPI Executable
$(EXEC_MPI): $(OBJS_MPI)
	$(CC) $(CFLAGS) $(INCLUDES) -o $(EXEC_MPI) $(MAIN) $(SRCS_MPI)
$(OBJS_MPI): $(SRCS_MPI)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# Clean
clean:
	-@rm *.o *.out $(EXEC_DEF) $(EXEC_SER) $(EXEC_OMP) $(EXEC_MPI) serial/*.o openmp/*.o mpi/*.o 2>/dev/null || true