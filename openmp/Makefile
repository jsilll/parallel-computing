ifeq ($(COMP),)
	CC = g++
else
	CC = $(COMP)
endif

CFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -Werror -fopenmp

SRC = $(wildcard *.cpp)
OBJ = $(patsubst %.cpp, %.o, $(SRC))

EXEC = tsp-omp

all: CFLAGS += -O3
all: $(EXEC)

debug: CFLAGS += -DDEBUG -g -O0
debug: $(EXEC) 

$(EXEC): $(OBJ)
	$(CC) $(CFLAGS) -o $(EXEC) $(OBJ)

%.o: %.cpp
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	-@rm *.o *.out $(EXEC) 2>/dev/null || true