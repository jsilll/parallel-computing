# Add CC and CFLAGS to the environment variables

INCLUDES = -I./include
CC = g++	# compiler
# add c++17 flag to the compiler flags
CFLAGS = -std=c++17 -O3	# compiler flags
EXEC_TSP = tsp
EXEC_OMP = omp
EXEC_MPI = mpi_exec

# all: $(EXEC_TSP)
# all: $(EXEC_OMP)
all: $(EXEC_MPI)

SRCS_TSP = $(wildcard serial/*.cpp)
# compile all .cpp in serial directory into .o files
OBJS_TSP = $(SRCS_TSP:.cpp=.o)
# tsp is the name of the executable
# create the executable with include directory
$(EXEC_TSP): $(OBJS_TSP)
	$(CC) $(CFLAGS) $(INCLUDES) -o $(EXEC_TSP) $(SRCS_TSP) ; mv $(EXEC_TSP) tsp

# create the executable with include directory
# grab all .cpp in the directory serial
SRCS_OMP = $(wildcard openMP/*.cpp)
# compile all .cpp in serial directory into .o files
OBJS_OMP = $(SRCS_OMP:.cpp=.o)
# tsp is the name of the executable
$(EXEC_OMP): $(OBJS_OMP)
	$(CC) $(CFLAGS) $(INCLUDES) -o $(EXEC_OMP) $(SRCS_OMP) ; mv $(EXEC_OMP) tsp


# grab all .cpp in the directory serial
SRCS_MPI = $(wildcard MPI/*.cpp)
# compile all .cpp in serial directory into .o files
OBJS_MPI = $(SRCS_MPI:.cpp=.o)
# tsp is the name of the executable
# create the executable
$(EXEC_MPI): $(OBJS_MPI)
	$(CC) $(CFLAGS) $(INCLUDES) -o $(EXEC_MPI) $(SRCS_MPI) ; mv $(EXEC_MPI) tsp


clean:
	rm -rf *.o *.out tsp serial/*.o openMP/*.o MPI/*.o





