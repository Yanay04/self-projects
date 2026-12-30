############################################################
# TCP / UDP Build System
#
# Description:
#   Generic build system for the TCP/UDP programs. Every program is
#   a main file test/<module>.c (udp_ping, udp_pong, tcp_client...).
#   The library sources it needs from src/ are found automatically
#   by tracing #include dependencies (include/<x>.h -> src/<x>.c).
#
#   Regular module build (builds, then runs with ARGS):
#       make debug MODULE=<module> ARGS="<program arguments>"
#       make release MODULE=<module> ARGS="<program arguments>"
#
#   Builds and runs:
#       bin/debug/<module>
#       bin/release/<module>
#
#   Full project build (every non-empty test/*.c, both configs):
#       make all
#
# Usage:
#   make debug MODULE=<module_name> ARGS="..."
#   make release MODULE=<module_name> ARGS="..."
#   make vlg MODULE=<module_name> ARGS="..."
#   make gdb MODULE=<module_name>
#   make clean MODULE=<module_name>
#   make clean-all
#   make print MODULE=<module_name>
#   make all
#
# Examples:
#   make debug MODULE=udp_pong ARGS="5050"
#   make debug MODULE=udp_ping ARGS="127.0.0.1 5050"
#
############################################################

CC = gcc

PTHREAD_FLAGS = -pthread

BASE_FLAGS = -ansi -pedantic-errors -Wall -Wextra $(PTHREAD_FLAGS)
DEBUG_FLAGS = -g
RELEASE_FLAGS = -DNDEBUG -O3
DEP_FLAGS = -MMD -MP

INCLUDE = -Iinclude

DEBUG_DIR = bin/debug
RELEASE_DIR = bin/release

ARGS ?=

# every main that is not an empty placeholder file
TEST_MODULES = $(patsubst test/%.c,%,$(shell find test -name '*.c' -size +0 2>/dev/null))

NEED_MODULE_TARGETS = debug release vlg gdb print clean

ifneq ($(filter $(NEED_MODULE_TARGETS),$(MAKECMDGOALS)),)
ifndef MODULE
$(error Please provide MODULE=<module_name>)
endif
endif

TEST_SRC = test/$(MODULE).c

DEBUG_TARGET = $(DEBUG_DIR)/$(MODULE)
RELEASE_TARGET = $(RELEASE_DIR)/$(MODULE)

define FIND_SOURCES
seen=""; \
queue="$(TEST_SRC)"; \
while [ -n "$$queue" ]; do \
	set -- $$queue; \
	file="$$1"; \
	shift; \
	queue="$$*"; \
	case " $$seen " in \
		*" $$file "*) continue ;; \
	esac; \
	seen="$$seen $$file"; \
	if [ -f "$$file" ]; then \
		headers=$$($(CC) $(BASE_FLAGS) $(INCLUDE) -MM "$$file" 2>/dev/null | \
			tr ' ' '\n' | \
			sed 's/\\//g' | \
			grep '^include/.*\.h$$'); \
		for header in $$headers; do \
			base=$$(basename "$$header" .h); \
			source="src/$$base.c"; \
			if [ -f "$$source" ]; then \
				queue="$$queue $$source"; \
			fi; \
		done; \
	fi; \
done; \
echo $$seen
endef

ALL_SRC = $(shell $(FIND_SOURCES))
SRC = $(filter src/%.c,$(ALL_SRC))

DEBUG_OBJS = $(patsubst src/%.c,$(DEBUG_DIR)/%.o,$(SRC))
RELEASE_OBJS = $(patsubst src/%.c,$(RELEASE_DIR)/%.o,$(SRC))

DEBUG_MAIN_OBJ = $(DEBUG_DIR)/$(MODULE).o
RELEASE_MAIN_OBJ = $(RELEASE_DIR)/$(MODULE).o

debug: CFLAGS = $(BASE_FLAGS) $(DEBUG_FLAGS)
debug: $(DEBUG_TARGET)
	./$(DEBUG_TARGET) $(ARGS)

release: CFLAGS = $(BASE_FLAGS) $(RELEASE_FLAGS)
release: $(RELEASE_TARGET)
	./$(RELEASE_TARGET) $(ARGS)

all:
	@for module in $(TEST_MODULES); do \
		echo "Building $$module (Debug)..."; \
		$(MAKE) --no-print-directory build-debug MODULE=$$module || exit 1; \
		echo "Building $$module (Release)..."; \
		$(MAKE) --no-print-directory build-release MODULE=$$module || exit 1; \
	done

build-debug: CFLAGS = $(BASE_FLAGS) $(DEBUG_FLAGS)
build-debug: $(DEBUG_TARGET)

build-release: CFLAGS = $(BASE_FLAGS) $(RELEASE_FLAGS)
build-release: $(RELEASE_TARGET)

$(DEBUG_TARGET): $(DEBUG_OBJS) $(DEBUG_MAIN_OBJ)
	$(CC) $(CFLAGS) $(DEBUG_OBJS) $(DEBUG_MAIN_OBJ) -o $@

$(RELEASE_TARGET): $(RELEASE_OBJS) $(RELEASE_MAIN_OBJ)
	$(CC) $(CFLAGS) $(RELEASE_OBJS) $(RELEASE_MAIN_OBJ) -o $@

vlg: CFLAGS = $(BASE_FLAGS) $(DEBUG_FLAGS)
vlg: $(DEBUG_TARGET)
	valgrind --leak-check=yes --track-origins=yes $(DEBUG_TARGET) $(ARGS)

GDB ?= gdb

gdb: CFLAGS = $(BASE_FLAGS) $(DEBUG_FLAGS)
gdb: $(DEBUG_TARGET)
	$(GDB) $(DEBUG_TARGET)

$(DEBUG_DIR)/%.o: src/%.c
	mkdir -p $(DEBUG_DIR)
	$(CC) $(CFLAGS) $(DEP_FLAGS) $(INCLUDE) -c $< -o $@

$(RELEASE_DIR)/%.o: src/%.c
	mkdir -p $(RELEASE_DIR)
	$(CC) $(CFLAGS) $(DEP_FLAGS) $(INCLUDE) -c $< -o $@

$(DEBUG_DIR)/%.o: test/%.c
	mkdir -p $(DEBUG_DIR)
	$(CC) $(CFLAGS) $(DEP_FLAGS) $(INCLUDE) -c $< -o $@

$(RELEASE_DIR)/%.o: test/%.c
	mkdir -p $(RELEASE_DIR)
	$(CC) $(CFLAGS) $(DEP_FLAGS) $(INCLUDE) -c $< -o $@

clean:
	rm -f $(DEBUG_TARGET)
	rm -f $(RELEASE_TARGET)
	rm -f $(DEBUG_OBJS) $(DEBUG_MAIN_OBJ)
	rm -f $(RELEASE_OBJS) $(RELEASE_MAIN_OBJ)
	rm -f $(DEBUG_OBJS:.o=.d) $(DEBUG_MAIN_OBJ:.o=.d)
	rm -f $(RELEASE_OBJS:.o=.d) $(RELEASE_MAIN_OBJ:.o=.d)

clean-all:
	rm -rf $(DEBUG_DIR) $(RELEASE_DIR)

print:
	@echo "========================================="
	@echo "Module:        $(MODULE)"
	@echo "Main source:   $(TEST_SRC)"
	@echo
	@echo "Test modules:"
	@echo "  $(TEST_MODULES)"
	@echo
	@echo "Library sources:"
	@echo "  $(SRC)"
	@echo
	@echo "Debug target:"
	@echo "  $(DEBUG_TARGET)"
	@echo
	@echo "Release target:"
	@echo "  $(RELEASE_TARGET)"
	@echo "========================================="

-include $(DEBUG_OBJS:.o=.d)
-include $(RELEASE_OBJS:.o=.d)
-include $(DEBUG_MAIN_OBJ:.o=.d)
-include $(RELEASE_MAIN_OBJ:.o=.d)

.PHONY: debug release all build-debug build-release vlg gdb clean clean-all print
