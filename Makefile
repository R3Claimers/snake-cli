CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pthread
TARGET = snake
TEST_TARGET = my_tests
SOURCES = main.cpp snake.cpp
TEST_SOURCES = snake_test.cpp snake.cpp
TEST_LIBS = -lgtest -lgtest_main

# Default target
all: $(TARGET)

# Build the main game
$(TARGET): $(SOURCES)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SOURCES)

# Build and run tests
test: $(TEST_TARGET)
	./$(TEST_TARGET)

$(TEST_TARGET): $(TEST_SOURCES)
	$(CXX) $(CXXFLAGS) -o $(TEST_TARGET) $(TEST_SOURCES) $(TEST_LIBS)

# Clean build artifacts
clean:
	rm -f $(TARGET) $(TEST_TARGET)

# Run the game
run: $(TARGET)
	./$(TARGET)

# Install dependencies (Ubuntu/Debian)
install-deps:
	sudo apt-get update
	sudo apt-get install libgtest-dev build-essential

.PHONY: all test clean run install-deps