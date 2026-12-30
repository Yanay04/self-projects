CC = gcc

CFLAGS = -ansi -pedantic-errors -Wall -Wextra -g
CFLAGS += -pthread
CFLAGS += -Iinclude
CFLAGS += -I../ds/include

BIN_DIR = bin
SRC_DIR = src
TEST_DIR = test

LOGGER_SRC = $(SRC_DIR)/logger.c

WD_CLIENT_LIB = $(BIN_DIR)/libWD_client.so
WD_CLIENT_SRC = $(SRC_DIR)/watch_dog.c $(LOGGER_SRC)

WD_EXEC_TARGET = $(BIN_DIR)/WD
WD_EXEC_SRC = $(SRC_DIR)/watch_dog_exec.c $(LOGGER_SRC)


WD_BLACK_TEST_SRC = $(TEST_DIR)/watch_dog_black_box_test.c
WD_BLACK_TEST_TARGET = $(BIN_DIR)/watch_dog_black_box_test

SCHEDULER_SRC = ../ds/src/scheduler.c
TASK_SRC = ../ds/src/task.c
PQ_SRC = ../ds/src/priority_queue.c
HEAP_SRC = ../ds/src/heap.c
DVECTOR_SRC = ../ds/src/dvector.c
UID_SRC = ../ds/src/uid.c

DS_SRC = $(SCHEDULER_SRC) \
		 $(TASK_SRC) \
		 $(PQ_SRC) \
		 $(HEAP_SRC) \
		 $(DVECTOR_SRC) \
		 $(UID_SRC)

.PHONY: all white_box black_box stress clean vlg

# watch_dog.c hardcodes WD_PATH as "./bin/WD" (no debug/release
# subdirectory), but the test scripts look for binaries under
# bin/<debug|release>/. Rather than touching WD_PATH or the test scripts,
# bin/debug and bin/release are symlinked back to bin/ itself so both
# layouts resolve to the same binaries.
all: $(WD_CLIENT_LIB) $(WD_EXEC_TARGET) $(WD_BLACK_TEST_TARGET) $(BIN_DIR)/debug $(BIN_DIR)/release

black_box: all
	./$(TEST_DIR)/watch_dog_black_box_test.sh debug

stress: black_box

vlg: all
	valgrind --trace-children=yes --leak-check=full --show-leak-kinds=all \
	--log-file=/tmp/vg-%p.log \
	./$(WD_WHITE_TEST_TARGET) measure

$(WD_CLIENT_LIB): $(WD_CLIENT_SRC) $(DS_SRC) | $(BIN_DIR)
	$(CC) $(CFLAGS) -fPIC -shared \
	$(WD_CLIENT_SRC) \
	$(DS_SRC) \
	-o $@

$(WD_BLACK_TEST_TARGET): $(WD_BLACK_TEST_SRC) $(WD_CLIENT_LIB) | $(BIN_DIR)
	$(CC) $(CFLAGS) \
	$(WD_BLACK_TEST_SRC) \
	-o $@ \
	-L$(BIN_DIR) -lWD_client -Wl,-rpath,'$$ORIGIN'

$(WD_EXEC_TARGET): $(WD_EXEC_SRC) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(WD_EXEC_SRC) -o $@

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(BIN_DIR)/debug: | $(BIN_DIR)
	ln -sfn . $(BIN_DIR)/debug

$(BIN_DIR)/release: | $(BIN_DIR)
	ln -sfn . $(BIN_DIR)/release

clean:
	rm -rf $(BIN_DIR)
