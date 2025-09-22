#include <gtest/gtest.h>
#include "snake.h"

// Test GameUtils functions
TEST(GameUtils, NextHeadRight) {
    pair<int, int> current = {5, 5};
    pair<int, int> expected = {5, 6};
    EXPECT_EQ(GameUtils::getNextHead(current, 'r'), expected);
}

TEST(GameUtils, NextHeadLeft) {
    pair<int, int> current = {5, 5};
    pair<int, int> expected = {5, 4};
    EXPECT_EQ(GameUtils::getNextHead(current, 'l'), expected);
}

TEST(GameUtils, NextHeadUp) {
    pair<int, int> current = {5, 5};
    pair<int, int> expected = {4, 5};
    EXPECT_EQ(GameUtils::getNextHead(current, 'u'), expected);
}

TEST(GameUtils, NextHeadDown) {
    pair<int, int> current = {5, 5};
    pair<int, int> expected = {6, 5};
    EXPECT_EQ(GameUtils::getNextHead(current, 'd'), expected);
}

// Test wrapping behavior
TEST(GameUtils, NextHeadRightWrap) {
    pair<int, int> current = {5, 9}; // At right edge
    pair<int, int> expected = {5, 0}; // Should wrap to left
    EXPECT_EQ(GameUtils::getNextHead(current, 'r'), expected);
}

TEST(GameUtils, NextHeadLeftWrap) {
    pair<int, int> current = {5, 0}; // At left edge
    pair<int, int> expected = {5, 9}; // Should wrap to right
    EXPECT_EQ(GameUtils::getNextHead(current, 'l'), expected);
}

TEST(GameUtils, NextHeadUpWrap) {
    pair<int, int> current = {0, 5}; // At top edge
    pair<int, int> expected = {9, 5}; // Should wrap to bottom
    EXPECT_EQ(GameUtils::getNextHead(current, 'u'), expected);
}

TEST(GameUtils, NextHeadDownWrap) {
    pair<int, int> current = {9, 5}; // At bottom edge
    pair<int, int> expected = {0, 5}; // Should wrap to top
    EXPECT_EQ(GameUtils::getNextHead(current, 'd'), expected);
}

// Test GameState functionality
TEST(GameState, InitialState) {
    GameState state;
    EXPECT_EQ(state.getDirection(), 'r');
    EXPECT_FALSE(state.isPaused());
    EXPECT_TRUE(state.isRunning());
    EXPECT_EQ(state.getScore(), 0);
    EXPECT_EQ(state.getMoves(), 0);
    EXPECT_FALSE(state.getSnake().empty());
}

TEST(GameState, DirectionSetting) {
    GameState state;
    state.setDirection('l');
    EXPECT_EQ(state.getDirection(), 'l');
    state.setDirection('u');
    EXPECT_EQ(state.getDirection(), 'u');
    state.setDirection('d');
    EXPECT_EQ(state.getDirection(), 'd');
}

TEST(GameState, ScoreManagement) {
    GameState state;
    state.addScore(10);
    EXPECT_EQ(state.getScore(), 10);
    state.addScore(20);
    EXPECT_EQ(state.getScore(), 30);
}

TEST(GameState, PauseToggle) {
    GameState state;
    EXPECT_FALSE(state.isPaused());
    state.setPaused(true);
    EXPECT_TRUE(state.isPaused());
    state.setPaused(false);
    EXPECT_FALSE(state.isPaused());
}

TEST(GameState, SnakeOperations) {
    GameState state;
    
    // Test initial snake
    auto snake = state.getSnake();
    EXPECT_EQ(snake.size(), 1);
    EXPECT_TRUE(state.isSnakeAt({0, 0}));
    
    // Add segments
    state.addSnakeSegment({0, 1});
    EXPECT_TRUE(state.isSnakeAt({0, 1}));
    EXPECT_EQ(state.getSnake().size(), 2);
    
    // Remove tail
    state.removeSnakeTail();
    EXPECT_FALSE(state.isSnakeAt({0, 0}));
    EXPECT_EQ(state.getSnake().size(), 1);
}

// Test GameUtils food generation
TEST(GameUtils, FoodGenerationNotOnSnake) {
    GameState state;
    
    // Fill most of the grid with snake to make collision likely
    deque<pair<int, int>> bigSnake;
    for (int i = 0; i < GRID_SIZE - 2; i++) {
        for (int j = 0; j < GRID_SIZE; j++) {
            bigSnake.push_back({i, j});
        }
    }
    state.setSnake(bigSnake);
    
    for (int i = 0; i < 10; i++) {
        pair<int, int> food = GameUtils::generateFood(state);
        EXPECT_FALSE(state.isSnakeAt(food));
    }
}

TEST(GameUtils, SpeedCalculation) {
    // Test minimum speed limit
    int speed = GameUtils::calculateSpeed(20); // High food count
    EXPECT_GE(speed, MIN_SPEED);
    
    // Test base speed for no food
    speed = GameUtils::calculateSpeed(0);
    EXPECT_EQ(speed, BASE_SPEED);
    
    // Test decreasing speed
    int speed1 = GameUtils::calculateSpeed(1);
    int speed2 = GameUtils::calculateSpeed(2);
    EXPECT_GT(speed1, speed2);
}

TEST(GameUtils, ValidPosition) {
    EXPECT_TRUE(GameUtils::isValidPosition({0, 0}));
    EXPECT_TRUE(GameUtils::isValidPosition({5, 5}));
    EXPECT_TRUE(GameUtils::isValidPosition({9, 9}));
    
    EXPECT_FALSE(GameUtils::isValidPosition({-1, 0}));
    EXPECT_FALSE(GameUtils::isValidPosition({0, -1}));
    EXPECT_FALSE(GameUtils::isValidPosition({10, 0}));
    EXPECT_FALSE(GameUtils::isValidPosition({0, 10}));
}

// Test Leaderboard functionality
TEST(Leaderboard, ScoreAddition) {
    Leaderboard board;
    board.addScore(100);
    board.addScore(200);
    board.addScore(50);
    
    auto scores = board.getScores();
    EXPECT_EQ(scores.size(), 3);
    EXPECT_EQ(scores[0], 200); // Highest first
    EXPECT_EQ(scores[1], 100);
    EXPECT_EQ(scores[2], 50);
}

TEST(Leaderboard, MaxSizeLimit) {
    Leaderboard board;
    
    // Add more than max size
    for (int i = 0; i < MAX_LEADERBOARD_SIZE + 5; i++) {
        board.addScore(i * 10);
    }
    
    auto scores = board.getScores();
    EXPECT_EQ(scores.size(), MAX_LEADERBOARD_SIZE);
    
    // Should be sorted in descending order
    for (int i = 0; i < MAX_LEADERBOARD_SIZE - 1; i++) {
        EXPECT_GE(scores[i], scores[i + 1]);
    }
    
    // The highest score should be the last one added (14 * 10 = 140)
    EXPECT_EQ(scores[0], (MAX_LEADERBOARD_SIZE + 5 - 1) * 10);
}

// Test constants
TEST(Constants, ValidValues) {
    EXPECT_GT(GRID_SIZE, 0);
    EXPECT_GT(BASE_SPEED, MIN_SPEED);
    EXPECT_GT(SPEED_STEP, 0);
    EXPECT_GT(SCORE_INCREMENT, 0);
    EXPECT_GT(POISON_MOVE_INTERVAL, 0);
    EXPECT_GT(MAX_LEADERBOARD_SIZE, 0);
}

TEST(Constants, CharacterStrings) {
    EXPECT_FALSE(SNAKE_CHAR.empty());
    EXPECT_FALSE(FOOD_CHAR.empty());
    EXPECT_FALSE(POISON_CHAR.empty());
    EXPECT_FALSE(EMPTY_CHAR.empty());
}

/** 
 * g++ -o my_tests snake_test.cpp -lgtest -lgtest_main -pthread;
 * This command is a two-part shell command. Let's break it down.

  The first part is the compilation:
  g++ -o my_tests hello_gtest.cpp -lgtest -lgtest_main -pthread


   * g++: This invokes the GNU C++ compiler.
   * -o my_tests: This tells the compiler to create an executable file named
     my_tests.
   * hello_gtest.cpp: This is the C++ source file containing your tests.
   * -lgtest: This links the Google Test library, which provides the core testing
     framework.
   * -lgtest_main: This links a pre-compiled main function provided by Google
     Test, which saves you from writing your own main() to run the tests.
   * -pthread: This links the POSIX threads library, which is required by Google
     Test for its operation.
 * 
*/