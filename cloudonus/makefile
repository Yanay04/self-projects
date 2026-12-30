# ---- settings: change these per project ----
DIR     = concrete
FW      = framework
MAIN   = $(DIR)/test/cloud_on_us_test.cpp
TARGET  = $(DIR)/bin/server
ARGS    = /dev/nbd0 128
SUDO    = sudo
# MODULE=<name> runs framework/test/<name>_test.cpp instead of the server
# e.g.  make debug MODULE=factory
MODULE  =

# ---- compiler ----
CXX     = g++
FLAGS   = -std=c++20 -pedantic-errors -Wall -Wextra -Werror -pthread -rdynamic
INCLUDE = -I$(DIR)/include -I$(FW)/include

# ---- files ----
BIN  = $(DIR)/bin
SRC  = $(wildcard $(DIR)/src/*.cpp) $(MAIN)
OBJS = $(SRC:$(DIR)/%.cpp=$(BIN)/%.o)

# ---- what to build/run: the server, or a framework module test ----
ifeq ($(MODULE),)
GOAL    = $(TARGET)
RUNNER  = $(SUDO)
RUNARGS = $(ARGS)
else
GOAL    = $(FW)/bin/$(MODULE)_test
RUNNER  =
RUNARGS =
endif

# so_loader / plug_and_play tests need test_plugin.so in the dir they run from,
# so build it into framework/bin and run the test from there
PLUGIN_MODULES = so_loader plug_and_play
PLUGIN_SO      = $(FW)/bin/test_plugin.so
ifneq ($(filter $(MODULE),$(PLUGIN_MODULES)),)
EXTRA   = $(PLUGIN_SO)
RUNNER  = cd $(FW)/bin &&
endif

# ---- targets ----
debug: FLAGS += -g
debug: clean $(GOAL) $(EXTRA)
	$(RUNNER) $(CURDIR)/$(GOAL) $(RUNARGS)

release: FLAGS += -DNDEBUG -O3
release: clean $(GOAL) $(EXTRA)
	$(RUNNER) $(CURDIR)/$(GOAL) $(RUNARGS)

vlg: FLAGS += -g
vlg: clean $(GOAL) $(EXTRA)
	$(RUNNER) valgrind --leak-check=yes --track-origins=yes $(CURDIR)/$(GOAL) $(RUNARGS)

gdb: FLAGS += -g
gdb: clean $(GOAL) $(EXTRA)
	$(RUNNER) gdb --args $(CURDIR)/$(GOAL) $(RUNARGS)

# ---- framework component tests ----
SINGLETON_SRC = $(FW)/test/singleton_test.cpp
SINGLETON_BIN = $(FW)/bin/singleton_test

singleton: FLAGS += -g
singleton: $(SINGLETON_BIN)
	./$(SINGLETON_BIN)

$(SINGLETON_BIN): $(SINGLETON_SRC) $(FW)/include/singleton.hpp
	mkdir -p $(@D)
	$(CXX) $(FLAGS) -I$(FW)/include $< -o $@

# every class uses the logger, so every module test and the server link logger.cpp
LOGGER_SRC = $(FW)/src/logger.cpp
LOGGER_HDR = $(FW)/include/logger.hpp $(FW)/include/singleton.hpp

# thread_pool_test needs more .cpp files than the generic rule below
THREAD_POOL_SRC = $(FW)/src/thread_pool.cpp $(FW)/src/i_task.cpp $(FW)/src/i_cpf_task.cpp
THREAD_POOL_HDR = $(FW)/include/thread_pool.hpp $(FW)/include/thread_safe_pq.hpp \
                  $(FW)/include/i_task.hpp $(FW)/include/i_cpf_task.hpp

$(FW)/bin/thread_pool_test: $(FW)/test/thread_pool_test.cpp $(THREAD_POOL_SRC) $(THREAD_POOL_HDR) $(LOGGER_SRC) $(LOGGER_HDR)
	mkdir -p $(@D)
	$(CXX) $(FLAGS) -I$(FW)/include $(filter %.cpp,$^) -o $@

# ---- plug & play tests: each needs more .cpp files than the generic rule ----
DIR_MONITOR_SRC = $(FW)/src/dir_monitor.cpp
DIR_MONITOR_HDR = $(FW)/include/dir_monitor.hpp $(FW)/include/message_broker.hpp
SO_LOADER_SRC   = $(FW)/src/so_loader.cpp
SO_LOADER_HDR   = $(FW)/include/so_loader.hpp $(DIR_MONITOR_HDR)
PNP_SRC         = $(FW)/src/plug_and_play.cpp $(DIR_MONITOR_SRC) $(SO_LOADER_SRC)
PNP_HDR         = $(FW)/include/plug_and_play.hpp $(SO_LOADER_HDR)

$(FW)/bin/dir_monitor_test: $(FW)/test/dir_monitor_test.cpp $(DIR_MONITOR_SRC) $(DIR_MONITOR_HDR) $(LOGGER_SRC) $(LOGGER_HDR)
	mkdir -p $(@D)
	$(CXX) $(FLAGS) -I$(FW)/include $(filter %.cpp,$^) -o $@

$(FW)/bin/so_loader_test: $(FW)/test/so_loader_test.cpp $(SO_LOADER_SRC) $(SO_LOADER_HDR) $(LOGGER_SRC) $(LOGGER_HDR)
	mkdir -p $(@D)
	$(CXX) $(FLAGS) -I$(FW)/include $(filter %.cpp,$^) -ldl -o $@

$(FW)/bin/plug_and_play_test: $(FW)/test/plug_and_play_test.cpp $(PNP_SRC) $(PNP_HDR) $(LOGGER_SRC) $(LOGGER_HDR)
	mkdir -p $(@D)
	$(CXX) $(FLAGS) -I$(FW)/include $(filter %.cpp,$^) -ldl -o $@

# the test plugin: a global object counts loads / unloads in the test program
$(PLUGIN_SO): $(FW)/test/plugin_test.cpp
	mkdir -p $(@D)
	$(CXX) $(FLAGS) -fPIC -shared $< -o $@

# ---- CloudOnUs integration test (app/) ----
# make integration      -> builds the test + test_plugin.so and runs the server
# hot load while it runs:  cp app/bin/test_plugin.so app/bin/plugins/
APP          = app
APP_BIN      = $(APP)/bin
APP_TARGET   = $(APP_BIN)/cloudonus_integration
APP_PLUGIN   = $(APP_BIN)/test_plugin.so
APP_WATCHED  = $(APP_BIN)/plugins
APP_SRC      = $(APP)/test/cloudonus_integration.cpp $(wildcard $(APP)/tasks/*.cpp) \
               $(wildcard $(DIR)/src/*.cpp) \
               $(LOGGER_SRC) $(THREAD_POOL_SRC) $(PNP_SRC) \
               $(FW)/src/driver_data_decorator.cpp $(FW)/src/nbd_input_source.cpp \
               $(FW)/src/stdin_input_source.cpp $(FW)/src/signal_input_source.cpp \
               $(FW)/src/stop_task.cpp
APP_INCLUDE  = $(INCLUDE) -I$(APP)/tasks
# the test wants absolute paths for the plugin dir and the log file
APP_ARGS     = /dev/nbd0 128 $(CURDIR)/$(APP_WATCHED) $(CURDIR)/log/integration.txt

integration: FLAGS += -g
integration: clean_app $(APP_TARGET) $(APP_PLUGIN)
	mkdir -p $(APP_WATCHED) log
	$(SUDO) $(CURDIR)/$(APP_TARGET) $(APP_ARGS)

$(APP_TARGET): $(APP_SRC)
	mkdir -p $(@D)
	$(CXX) $(FLAGS) $(APP_INCLUDE) $^ -ldl -o $@

# built next to the watched dir, not inside it: copy it in to see a hot load
$(APP_PLUGIN): $(APP)/plugins/test_plugin.cpp
	mkdir -p $(@D)
	$(CXX) $(FLAGS) -fPIC -shared $< -o $@

clean_app:
	rm -rf $(APP_BIN)

# ---- build rules ----
# generic module test: <name>_test.cpp + logger.cpp (also covers logger_test)
$(FW)/bin/%_test: $(FW)/test/%_test.cpp $(LOGGER_SRC) $(LOGGER_HDR)
	mkdir -p $(@D)
	$(CXX) $(FLAGS) -I$(FW)/include $(filter %.cpp,$^) -o $@

# the server links the logger too
LOGGER_OBJ = $(BIN)/logger.o

$(LOGGER_OBJ): $(LOGGER_SRC) $(LOGGER_HDR)
	mkdir -p $(@D)
	$(CXX) $(FLAGS) $(INCLUDE) -c $< -o $@

$(TARGET): $(OBJS) $(LOGGER_OBJ)
	$(CXX) $(FLAGS) $(OBJS) $(LOGGER_OBJ) -o $@

$(BIN)/%.o: $(DIR)/%.cpp
	mkdir -p $(@D)
	$(CXX) $(FLAGS) $(INCLUDE) -c $< -o $@

clean: clean_app
	rm -rf $(BIN) $(FW)/bin

.PHONY: debug release vlg gdb singleton clean integration clean_app
