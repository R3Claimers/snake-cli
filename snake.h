#pragma once

#include <iostream>
#include <vector>
#include <chrono>
#include <thread>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>
#include <map>
#include <deque>
#include <algorithm>
#include <atomic>
#include <set>
#include <mutex>

using namespace std;

// Game constants
constexpr int GRID_SIZE = 10;
constexpr int BASE_SPEED = 500;
constexpr int MIN_SPEED = 100;
constexpr int SPEED_STEP = 50;
constexpr int SCORE_INCREMENT = 10;
constexpr int POISON_MOVE_INTERVAL = 5;
constexpr int MAX_LEADERBOARD_SIZE = 10;

// Character constants
const string SNAKE_CHAR = "🐍";
const string FOOD_CHAR = "🍎";
const string POISON_CHAR = "💀";
const string EMPTY_CHAR = "⬜";

// Forward declarations
class GameState;
class TerminalGuard;
class Renderer;
class Leaderboard;
class InputHandler;
class SnakeGame;

// Game state encapsulation
class GameState {
public:
    GameState();
    
    // Thread-safe accessors
    char getDirection() const;
    void setDirection(char dir);
    
    bool isPaused() const;
    void setPaused(bool p);
    
    bool isRunning() const;
    void setRunning(bool r);
    
    int getScore() const;
    void addScore(int points);
    
    const deque<pair<int, int>>& getSnake() const;
    void setSnake(const deque<pair<int, int>>& s);
    
    pair<int, int> getFood() const;
    void setFood(const pair<int, int>& f);
    
    pair<int, int> getPoison() const;
    void setPoison(const pair<int, int>& p);
    
    int getMoves() const;
    void incrementMoves();
    
    // Snake operations
    void addSnakeSegment(const pair<int, int>& head);
    void removeSnakeTail();
    bool isSnakeAt(const pair<int, int>& pos) const;
    
    // Reset game state
    void reset();
    
private:
    mutable mutex stateMutex;
    atomic<char> direction;
    atomic<bool> paused;
    atomic<bool> running;
    atomic<int> score;
    atomic<int> moves;
    
    deque<pair<int, int>> snake;
    set<pair<int, int>> snakeSet; // For O(1) lookup
    pair<int, int> food;
    pair<int, int> poison;
};

// RAII terminal management
class TerminalGuard {
public:
    TerminalGuard();
    ~TerminalGuard();
    
private:
    struct termios orig_termios;
};

// Rendering class
class Renderer {
public:
    void render(const GameState& state) const;
    void clearScreen() const;
    void showGameOver() const;
    void showScore(int score, int snakeLength) const;
    
private:
    void renderGrid(const GameState& state) const;
};

// Leaderboard management
class Leaderboard {
public:
    void addScore(int score);
    void display() const;
    const vector<int>& getScores() const;
    
private:
    vector<int> scores;
    mutable mutex scoresMutex;
};

// Input handling
class InputHandler {
public:
    InputHandler(GameState& state);
    ~InputHandler();
    
    void start();
    void stop();
    
private:
    void inputLoop();
    
    GameState& gameState;
    thread inputThread;
    atomic<bool> shouldStop;
    map<char, char> keymap;
};

// Game utilities
class GameUtils {
public:
    static pair<int, int> generateFood(const GameState& state, 
                                      const pair<int, int>& otherFood = {-1, -1});
    static pair<int, int> getNextHead(const pair<int, int>& current, char direction);
    static int calculateSpeed(int foodEaten);
    static bool isValidPosition(const pair<int, int>& pos);
};

// Main game class
class SnakeGame {
public:
    SnakeGame();
    ~SnakeGame();
    
    void run();
    
private:
    void initializeGame();
    bool playGame();
    bool askPlayAgain();
    void updateGame();
    bool checkCollisions();
    void handleFoodConsumption();
    void updatePoisonPosition();
    
    GameState gameState;
    Renderer renderer;
    Leaderboard leaderboard;
    unique_ptr<InputHandler> inputHandler;
    unique_ptr<TerminalGuard> terminalGuard;
};
