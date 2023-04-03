ifeq ($(COMP),)
	CC = mpic++
else
	CC = $(COMP)
endif

CFLAGS = -std=c++17 -fopenmp

SRC = $(wildcard *.cpp)
OBJ = $(patsubst %.cpp, %.o, $(SRC))

EXEC = tsp-mpi

all: CFLAGS += -O3
all: $(EXEC)

debug: CFLAGS += -DDEBUG -g -O0 -fsanitize=address
debug: $(EXEC) 

$(EXEC): $(OBJ)
	$(CC) $(CFLAGS) -o $(EXEC) $(OBJ)

%.o: %.cpp
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	-@rm *.o *.out $(EXEC) 2>/dev/null || true