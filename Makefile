CXX      := g++

CXXFLAGS := -std=c++23 -Wall -Wextra -Wpedantic -Wsign-conversion -Wsign-compare \
            -g -O3 -fno-omit-frame-pointer \
            -Iinclude -Iexternal

# =========================
# Core sources (librería)
# =========================
CORE_SRC := \
	src/secure_socket.cpp \
	src/congestion/congestion_controller.cpp \
	src/congestion/congestion_state.cpp \
	src/congestion/slow_start.cpp \
	src/congestion/fast_recovery.cpp \
	src/congestion/congestion_avoidance.cpp \
	src/congestion/rtt_calculator.cpp \
	src/logger/logger.cpp \
	src/message/message.cpp \
	src/message/message_queue.cpp \
	src/stream/data_stream.cpp \
	src/state/state.cpp \
	src/state/client.cpp \
	src/state/server.cpp \
	src/state/connected.cpp \
	src/state/initialized.cpp \
	src/state/listening.cpp

CORE_OBJ := $(CORE_SRC:.cpp=.o)

# =========================
# App
# =========================
APP_TARGET := secure_socket
APP_SRC    := app/main.cpp
APP_OBJ    := $(APP_SRC:.cpp=.o)

# =========================
# Tests
# =========================
TEST_TARGET := secure_socket_tests
TEST_SRC := \
	external/catch2/catch_amalgamated.cpp \
	tests/test_main.cpp \
	tests/test_data_stream.cpp \
	tests/test_secure_socket.cpp

TEST_OBJ := $(TEST_SRC:.cpp=.o)

# =========================
# Targets
# =========================
.PHONY: all app tests clean

all: $(APP_TARGET)

$(APP_TARGET): $(CORE_OBJ) $(APP_OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@

tests: $(TEST_TARGET)

$(TEST_TARGET): $(CORE_OBJ) $(TEST_OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@

# =========================
# Compile rule
# =========================
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# =========================
# Clean
# =========================
clean:
	rm -f \
		$(CORE_OBJ) \
		$(APP_OBJ) \
		$(TEST_OBJ) \
		$(APP_TARGET) \
		$(TEST_TARGET)
