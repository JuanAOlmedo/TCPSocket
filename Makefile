CXX      := g++
CXXFLAGS := -std=c++23 -Wall -Wextra -Wpedantic -g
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
	messages/data_stream.cpp

OBJ := $(SRC:.cpp=.o)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET)
