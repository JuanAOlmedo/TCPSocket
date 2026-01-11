CXX      := g++
CXXFLAGS := -std=c++23 -Wall -Wextra -Wpedantic -g -Iexternal
TARGET   := app

SRC := \
	main.cpp \
	sockets.cpp \
	state/state.cpp \
	state/client.cpp \
	state/server.cpp \
	state/connected.cpp \
	state/initialized.cpp \
	state/listening.cpp \
	messages/message.cpp \
	messages/message_queue.cpp \
	messages/rtt_calculator.cpp \
	messages/congestion_controller.cpp \
	messages/data_stream.cpp

OBJ := $(SRC:.cpp=.o)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TEST_OBJ) $(TARGET) $(TEST_TARGET)

TEST_TARGET := test

TEST_SRC := \
	external/catch2/catch_amalgamated.cpp \
	tests/test_data_stream.cpp \
	tests/test_secure_socket.cpp \
	sockets.cpp \
	messages/data_stream.cpp \
	state/state.cpp \
	state/client.cpp \
	state/server.cpp \
	state/connected.cpp \
	state/initialized.cpp \
	state/listening.cpp \
	messages/message.cpp \
	messages/message_queue.cpp \
	messages/rtt_calculator.cpp \
	messages/congestion_controller.cpp \
	messages/data_stream.cpp

TEST_OBJ := $(TEST_SRC:.cpp=.o)

tests: $(TEST_OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $(TEST_TARGET)
