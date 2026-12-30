############################################################
# Data Structures Build System
#
# Description:
#   Generic build system for DS modules.
#
#   Regular module build:
#       make debug MODULE=<module>
#       make release MODULE=<module>
#
#   Builds one shared object only for the selected module:
#       bin/debug/lib<module>.so
#       bin/release/lib<module>.so
#
#   Full project build:
#       make all
#
#   Builds one big shared object from all DS sources:
#       bin/debug/libds.so
#       bin/release/libds.so
#
#   Then builds all test executables linked with libds.so.
#
#   Test:
#       make test
#
#   Builds all if needed, then runs all debug test executables.
#
# Usage:
#   make debug MODULE=<module_name>
#   make release MODULE=<module_name>
#   make vlg MODULE=<module_name>
#   make gdb MODULE=<module_name>
#   make clean MODULE=<module_name>
#   make clean-all
#   make print MODULE=<module_name>
#   make all
#   make test
#
############################################################

CC = gcc

BASE_FLAGS = -ansi -pedantic-errors -Wall -Wextra
DEBUG_FLAGS = -g
RELEASE_FLAGS = -DNDEBUG -O3
DEP_FLAGS = -MMD -MP
PTHREAD_FLAGS = -pthread
PIC_FLAGS = -fPIC
MATH_FLAGS = -lm

INCLUDE = -Iinclude

DEBUG_DIR = bin/debug
RELEASE_DIR = bin/release

SRC_ALL = $(wildcard src/*.c)
MODULES = $(patsubst src/%.c,%,$(SRC_ALL))
TEST_MODULES = $(patsubst test/%_test.c,%,$(wildcard test/*_test.c))

DS_DEBUG_OBJS = $(patsubst src/%.c,$(DEBUG_DIR)/%.o,$(SRC_ALL))
DS_RELEASE_OBJS = $(patsubst src/%.c,$(RELEASE_DIR)/%.o,$(SRC_ALL))

DS_DEBUG_SHARED = $(DEBUG_DIR)/libds.so
DS_RELEASE_SHARED = $(RELEASE_DIR)/libds.so

NEED_MODULE_TARGETS = debug release vlg gdb print clean run-debug run-release

ifneq ($(filter $(NEED_MODULE_TARGETS),$(MAKECMDGOALS)),)
ifndef MODULE
$(error Please provide MODULE=<module_name>)
endif
endif

MAIN_SRC = src/$(MODULE).c
TEST_SRC = test/$(MODULE)_test.c

TARGET_NAME = $(MODULE)_test

DEBUG_TARGET = $(DEBUG_DIR)/$(TARGET_NAME)
RELEASE_TARGET = $(RELEASE_DIR)/$(TARGET_NAME)

DEBUG_SHARED = $(DEBUG_DIR)/lib$(MODULE).so
RELEASE_SHARED = $(RELEASE_DIR)/lib$(MODULE).so

define FIND_SOURCES
seen=""; \
queue="$(MAIN_SRC) $(TEST_SRC)"; \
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

DEBUG_TEST_OBJ = $(DEBUG_DIR)/$(MODULE)_test.o
RELEASE_TEST_OBJ = $(RELEASE_DIR)/$(MODULE)_test.o

debug: CFLAGS = $(BASE_FLAGS) $(DEBUG_FLAGS)
debug: $(DEBUG_TARGET)
	./$(DEBUG_TARGET)

release: CFLAGS = $(BASE_FLAGS) $(RELEASE_FLAGS)
release: $(RELEASE_TARGET)
	./$(RELEASE_TARGET)

all: CFLAGS = $(BASE_FLAGS) $(DEBUG_FLAGS)
all:
	@echo
	@echo "==============================================="
	@echo "Building complete DS shared libraries..."
	@echo "==============================================="
	@echo

	@$(MAKE) CFLAGS="$(BASE_FLAGS) $(DEBUG_FLAGS)" $(DS_DEBUG_SHARED)
	@$(MAKE) CFLAGS="$(BASE_FLAGS) $(RELEASE_FLAGS)" $(DS_RELEASE_SHARED)

	@for module in $(TEST_MODULES); do \
		echo "Building $$module (Debug)..."; \
		$(MAKE) build-debug-with-ds MODULE=$$module; \
	done

	@for module in $(TEST_MODULES); do \
		echo "Building $$module (Release)..."; \
		$(MAKE) build-release-with-ds MODULE=$$module; \
	done

	@echo
	@echo "==============================================="
	@echo "Built libds.so from $(words $(MODULES)) modules."
	@echo
	@echo "Modules included:"
	@for module in $(MODULES); do \
		echo "  - $$module"; \
	done
	@echo "==============================================="

test: all
	@echo
	@echo "==============================================="
	@echo "Running all DS tests..."
	@echo "==============================================="
	@echo

	@for module in $(TEST_MODULES); do \
		printf "\033[1;34m[ RUN ] %-20s\033[0m\n" "$$module"; \
		$(DEBUG_DIR)/$${module}_test; \
	done

	@echo
	@echo "==============================================="
	@echo "All DS tests completed successfully."
	@echo "Every executable linked against libds.so passed."
	@echo "==============================================="

build-debug-with-ds: CFLAGS = $(BASE_FLAGS) $(DEBUG_FLAGS)
build-debug-with-ds: $(DS_DEBUG_SHARED) $(DEBUG_TEST_OBJ)
	$(CC) $(CFLAGS) $(PTHREAD_FLAGS) $(INCLUDE) \
	$(DEBUG_TEST_OBJ) -L$(DEBUG_DIR) -lds \
	-Wl,-rpath,'$$ORIGIN' -o $(DEBUG_TARGET) $(MATH_FLAGS)

build-release-with-ds: CFLAGS = $(BASE_FLAGS) $(RELEASE_FLAGS)
build-release-with-ds: $(DS_RELEASE_SHARED) $(RELEASE_TEST_OBJ)
	$(CC) $(CFLAGS) $(PTHREAD_FLAGS) $(INCLUDE) \
	$(RELEASE_TEST_OBJ) -L$(RELEASE_DIR) -lds \
	-Wl,-rpath,'$$ORIGIN' -o $(RELEASE_TARGET) $(MATH_FLAGS)

$(DEBUG_TARGET): $(DEBUG_SHARED) $(DEBUG_TEST_OBJ)
	$(CC) $(CFLAGS) $(PTHREAD_FLAGS) $(INCLUDE) \
	$(DEBUG_TEST_OBJ) -L$(DEBUG_DIR) -l$(MODULE) \
	-Wl,-rpath,'$$ORIGIN' -o $(DEBUG_TARGET) $(MATH_FLAGS)

$(RELEASE_TARGET): $(RELEASE_SHARED) $(RELEASE_TEST_OBJ)
	$(CC) $(CFLAGS) $(PTHREAD_FLAGS) $(INCLUDE) \
	$(RELEASE_TEST_OBJ) -L$(RELEASE_DIR) -l$(MODULE) \
	-Wl,-rpath,'$$ORIGIN' -o $(RELEASE_TARGET) $(MATH_FLAGS)

$(DEBUG_SHARED): $(DEBUG_OBJS)
	$(CC) -shared $(PTHREAD_FLAGS) $(DEBUG_OBJS) -o $(DEBUG_SHARED)

$(RELEASE_SHARED): $(RELEASE_OBJS)
	$(CC) -shared $(PTHREAD_FLAGS) $(RELEASE_OBJS) -o $(RELEASE_SHARED)

$(DS_DEBUG_SHARED): $(DS_DEBUG_OBJS)
	$(CC) -shared $(PTHREAD_FLAGS) $(DS_DEBUG_OBJS) -o $(DS_DEBUG_SHARED)

$(DS_RELEASE_SHARED): $(DS_RELEASE_OBJS)
	$(CC) -shared $(PTHREAD_FLAGS) $(DS_RELEASE_OBJS) -o $(DS_RELEASE_SHARED)

run-debug:
	@printf "\033[1;34m[ RUN ] %-20s\033[0m\n" "$(MODULE)"
	@$(DEBUG_TARGET)

run-release:
	@printf "\033[1;34m[ RUN ] %-20s\033[0m\n" "$(MODULE)"
	@$(RELEASE_TARGET)

vlg: CFLAGS = $(BASE_FLAGS) $(DEBUG_FLAGS)
vlg: $(DEBUG_TARGET)
	valgrind --leak-check=yes --track-origins=yes $(DEBUG_TARGET)

GDB ?= gdb

gdb: CFLAGS = $(BASE_FLAGS) $(DEBUG_FLAGS)
gdb: $(DEBUG_TARGET)
	$(GDB) $(DEBUG_TARGET)

$(DEBUG_DIR)/%.o: src/%.c
	mkdir -p $(DEBUG_DIR)
	$(CC) $(CFLAGS) $(PIC_FLAGS) $(PTHREAD_FLAGS) $(DEP_FLAGS) $(INCLUDE) -c $< -o $@

$(RELEASE_DIR)/%.o: src/%.c
	mkdir -p $(RELEASE_DIR)
	$(CC) $(CFLAGS) $(PIC_FLAGS) $(PTHREAD_FLAGS) $(DEP_FLAGS) $(INCLUDE) -c $< -o $@

$(DEBUG_TEST_OBJ): $(TEST_SRC)
	mkdir -p $(DEBUG_DIR)
	$(CC) $(CFLAGS) $(PTHREAD_FLAGS) $(DEP_FLAGS) $(INCLUDE) -c $(TEST_SRC) -o $@

$(RELEASE_TEST_OBJ): $(TEST_SRC)
	mkdir -p $(RELEASE_DIR)
	$(CC) $(CFLAGS) $(PTHREAD_FLAGS) $(DEP_FLAGS) $(INCLUDE) -c $(TEST_SRC) -o $@

clean:
	rm -f $(DEBUG_TARGET)
	rm -f $(RELEASE_TARGET)
	rm -f $(DEBUG_SHARED)
	rm -f $(RELEASE_SHARED)
	rm -f $(DEBUG_OBJS)
	rm -f $(RELEASE_OBJS)
	rm -f $(DEBUG_TEST_OBJ)
	rm -f $(RELEASE_TEST_OBJ)
	rm -f $(DEBUG_OBJS:.o=.d)
	rm -f $(RELEASE_OBJS:.o=.d)
	rm -f $(DEBUG_TEST_OBJ:.o=.d)
	rm -f $(RELEASE_TEST_OBJ:.o=.d)

clean-all:
	find $(DEBUG_DIR) -mindepth 1 ! -name dummy.md -delete
	find $(RELEASE_DIR) -mindepth 1 ! -name dummy.md -delete

print:
	@echo "========================================="
	@echo "Module:        $(MODULE)"
	@echo "Main source:   $(MAIN_SRC)"
	@echo "Test source:   $(TEST_SRC)"
	@echo
	@echo "All modules:"
	@echo "  $(MODULES)"
	@echo
	@echo "Test modules:"
	@echo "  $(TEST_MODULES)"
	@echo
	@echo "Module sources:"
	@echo "  $(SRC)"
	@echo
	@echo "Debug target:"
	@echo "  $(DEBUG_TARGET)"
	@echo
	@echo "Release target:"
	@echo "  $(RELEASE_TARGET)"
	@echo
	@echo "Debug shared:"
	@echo "  $(DEBUG_SHARED)"
	@echo
	@echo "Release shared:"
	@echo "  $(RELEASE_SHARED)"
	@echo
	@echo "Big DS debug shared:"
	@echo "  $(DS_DEBUG_SHARED)"
	@echo
	@echo "Big DS release shared:"
	@echo "  $(DS_RELEASE_SHARED)"
	@echo "========================================="

-include $(DEBUG_OBJS:.o=.d)
-include $(RELEASE_OBJS:.o=.d)
-include $(DS_DEBUG_OBJS:.o=.d)
-include $(DS_RELEASE_OBJS:.o=.d)
-include $(DEBUG_TEST_OBJ:.o=.d)
-include $(RELEASE_TEST_OBJ:.o=.d)

.PHONY: debug release run-debug run-release all test \
        build-debug-with-ds build-release-with-ds \
        vlg gdb clean clean-all print