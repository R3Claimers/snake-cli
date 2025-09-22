# Snake Game CLI 🐍

A terminal-based Snake game implemented in C++ with modern software engineering practices.

## 🚀 Building and Running

### Prerequisites
```bash
sudo apt-get update
sudo apt-get install build-essential libgtest-dev
```

### Build Options

#### Using Makefile (Recommended)
```bash
# Build the game
make

# Build and run tests
make test

# Run the game
make run

# Clean build artifacts
make clean
```

#### Manual Compilation
```bash
# Build game
g++ -std=c++17 -Wall -Wextra -pthread -o snake main.cpp snake.cpp

# Build tests  
g++ -std=c++17 -Wall -Wextra -pthread -o my_tests snake_test.cpp snake.cpp -lgtest -lgtest_main

# Run
./snake
./my_tests
```

