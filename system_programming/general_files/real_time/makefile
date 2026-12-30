CC = gcc

CFLAGS = -ansi -pedantic-errors -Wall -Wextra -g
CFLAGS += -I../../../ds/include

BIN_DIR = bin

MODULE = real_time_alarm
TARGET = $(BIN_DIR)/$(MODULE)

SRC = $(MODULE).c

SCHEDULER_SRC = ../../../ds/src/scheduler.c
TASK_SRC = ../../../ds/src/task.c
PQ_SRC = ../../../ds/src/priority_queue.c
HEAP_SRC = ../../../ds/src/heap.c
DVECTOR_SRC = ../../../ds/src/dvector.c
UID_SRC = ../../../ds/src/uid.c

.PHONY: debug clean

debug: $(TARGET)
	./$(TARGET)

$(TARGET): $(SRC) \
		   $(SCHEDULER_SRC) \
		   $(TASK_SRC) \
		   $(PQ_SRC) \
		   $(HEAP_SRC) \
		   $(DVECTOR_SRC) \
		   $(UID_SRC) | $(BIN_DIR)
	$(CC) $(CFLAGS) \
	$(SRC) \
	$(SCHEDULER_SRC) \
	$(TASK_SRC) \
	$(PQ_SRC) \
	$(HEAP_SRC) \
	$(DVECTOR_SRC) \
	$(UID_SRC) \
	-o $@

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

clean:
	rm -f $(BIN_DIR)/*
