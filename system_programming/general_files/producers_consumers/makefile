CC = gcc

CFLAGS = -ansi -pedantic-errors -Wall -Wextra -g
CFLAGS += -pthread
CFLAGS += -I../../../ds/include

BIN_DIR = bin

EX1_TARGET = $(BIN_DIR)/producer_consumer1
EX1_SRC = exe1.c

EX2_TARGET = $(BIN_DIR)/producer_consumer2
EX2_SRC = exe2.c

EX3_TARGET = $(BIN_DIR)/producer_consumer3
EX3_SRC = exe3.c

EX4_TARGET = $(BIN_DIR)/producer_consumer4
EX4_SRC = exe4.c

EX5_TARGET = $(BIN_DIR)/producer_consumer5
EX5_SRC = exe5.c

EX6_TARGET = $(BIN_DIR)/producer_consumer6
EX6_SRC = exe6.c



SLL_SRC = ../../../ds/src/sll.c

.PHONY: ex1 ex2 ex3 ex4 ex5 ex6 clean

ex1: $(EX1_TARGET)
	./$(EX1_TARGET)

ex2: $(EX2_TARGET)
	./$(EX2_TARGET)

ex3: $(EX3_TARGET)
	./$(EX3_TARGET)

ex4: $(EX4_TARGET)
	./$(EX4_TARGET)

ex5: $(EX5_TARGET)
	./$(EX5_TARGET)

ex6: $(EX6_TARGET)
	./$(EX6_TARGET)		

$(EX1_TARGET): $(EX1_SRC) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(EX1_SRC) -o $@

$(EX2_TARGET): $(EX2_SRC) $(SLL_SRC) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(EX2_SRC) $(SLL_SRC) -o $@

$(EX3_TARGET): $(EX3_SRC) $(SLL_SRC) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(EX3_SRC) $(SLL_SRC) -o $@

$(EX4_TARGET): $(EX4_SRC) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(EX4_SRC) -o $@

$(EX5_TARGET): $(EX5_SRC) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(EX5_SRC) -o $@

$(EX6_TARGET): $(EX6_SRC) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(EX6_SRC) -o $@		


$(BIN_DIR):
	mkdir -p $(BIN_DIR)

clean:
	rm 