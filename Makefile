# Add CC and CFLAGS to the environment variables
CC = g++	
CFLAGS = -std=c++20 -O3	

MAIN = main.cpp
INCLUDES = -I./include

EXEC_TSP = tsp
EXEC_OMP = omp
EXEC_MPI = mpi_exec

all: $(EXEC_TSP)
# all: $(EXEC_OMP)
# all: $(EXEC_MPI)

SRCS_TSP = $(wildcard serial/*.cpp)
# compile all .cpp in serial directory into .o files and link them with INCLUDES
OBJS_TSP = $(SRCS_TSP:.cpp=.o)
# create the .o files
$(OBJS_TSP): $(SRCS_TSP)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@
# create the executable with include directory
$(EXEC_TSP): $(OBJS_TSP)
	$(CC) $(CFLAGS) $(INCLUDES) -o $(EXEC_TSP) $(MAIN) $(SRCS_TSP)

# create the executable with include directory
# grab all .cpp in the directory serial
SRCS_OMP = $(wildcard openMP/*.cpp)
# compile all .cpp in serial directory into .o files and link them with INCLUDES
OBJS_OMP = $(SRCS_OMP:.cpp=.o)
# create the .o files
$(OBJS_OMP): $(SRCS_OMP)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@
# tsp is the name of the executable
$(EXEC_OMP): $(OBJS_OMP)
	$(CC) $(CFLAGS) $(INCLUDES) -o $(EXEC_OMP) $(MAIN) $(SRCS_OMP) ; mv $(EXEC_OMP) tsp

# grab all .cpp in the directory serial
SRCS_MPI = $(wildcard MPI/*.cpp)
# compile all .cpp in serial directory into .o files and link them with INCLUDES
OBJS_MPI = $(SRCS_MPI:.cpp=.o)
# create the .o files
$(OBJS_MPI): $(SRCS_MPI)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@
# tsp is the name of the executable
$(EXEC_MPI): $(OBJS_MPI)
	$(CC) $(CFLAGS) $(INCLUDES) -o $(EXEC_MPI) $(MAIN) $(SRCS_MPI) ; mv $(EXEC_MPI) tsp

clean:
	rm -rf *.o *.out tsp serial/*.o openMP/*.o MPI/*.o