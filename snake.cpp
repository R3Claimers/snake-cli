#include "snake.h"
#include <sys/ioctl.h>

// GameState implementation
GameState::GameState() 
    : direction('r'), paused(false), running(true), score(0), moves(0) {
    snake.push_back({0, 0});
    snakeSet.insert({0, 0});
    food = {rand() % GRID_SIZE, rand() % GRID_SIZE};
    poison = {rand() % GRID_SIZE, rand() % GRID_SIZE};
}

char GameState::getDirection() const {
    return direction.load();
}

void GameState::setDirection(char dir) {
    direction.store(dir);
}

bool GameState::isPaused() const {
    return paused.load();
}

void GameState::setPaused(bool p) {
    paused.store(p);
}

bool GameState::isRunning() const {
    return running.load();
}

void GameState::setRunning(bool r) {
    running.store(r);
}

int GameState::getScore() const {
    return score.load();
}

void GameState::addScore(int points) {
    score.fetch_add(points);
}

const deque<pair<int, int>>& GameState::getSnake() const {
    lock_guard<mutex> lock(stateMutex);
    return snake;
}

void GameState::setSnake(const deque<pair<int, int>>& s) {
    lock_guard<mutex> lock(stateMutex);
    snake = s;
    snakeSet.clear();
    for (const auto& segment : snake) {
        snakeSet.insert(segment);
    }
}

pair<int, int> GameState::getFood() const {
    lock_guard<mutex> lock(stateMutex);
    return food;
}

void GameState::setFood(const pair<int, int>& f) {
    lock_guard<mutex> lock(stateMutex);
    food = f;
}

pair<int, int> GameState::getPoison() const {
    lock_guard<mutex> lock(stateMutex);
    return poison;
}

void GameState::setPoison(const pair<int, int>& p) {
    lock_guard<mutex> lock(stateMutex);
    poison = p;
}

int GameState::getMoves() const {
    return moves.load();
}

void GameState::incrementMoves() {
    moves.fetch_add(1);
}

void GameState::addSnakeSegment(const pair<int, int>& head) {
    lock_guard<mutex> lock(stateMutex);
    snake.push_back(head);
    snakeSet.insert(head);
}

void GameState::removeSnakeTail() {
    lock_guard<mutex> lock(stateMutex);
    if (!snake.empty()) {
        auto tail = snake.front();
        snake.pop_front();
        snakeSet.erase(tail);
    }
}

bool GameState::isSnakeAt(const pair<int, int>& pos) const {
    lock_guard<mutex> lock(stateMutex);
    return snakeSet.count(pos) > 0;
}

void GameState::reset() {
    lock_guard<mutex> lock(stateMutex);
    direction.store('r');
    paused.store(false);
    running.store(true);
    score.store(0);
    moves.store(0);
    
    snake.clear();
    snakeSet.clear();
    snake.push_back({0, 0});
    snakeSet.insert({0, 0});
    
    food = {rand() % GRID_SIZE, rand() % GRID_SIZE};
    poison = {rand() % GRID_SIZE, rand() % GRID_SIZE};
}

// TerminalGuard implementation
TerminalGuard::TerminalGuard() {
    tcgetattr(STDIN_FILENO, &orig_termios);
    struct termios newt = orig_termios;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
}

TerminalGuard::~TerminalGuard() {
    tcsetattr(STDIN_FILENO, TCSANOW, &orig_termios);
}

// Renderer implementation
void Renderer::render(const GameState& state) const {
    cout << "\033[H"; // Move cursor to top-left
    renderGrid(state);
    showScore(state.getScore(), state.getSnake().size());
}

void Renderer::clearScreen() const {
    system("clear");
}

void Renderer::showGameOver() const {
    clearScreen();
    cout << "Game Over!" << endl;
}

void Renderer::showScore(int score, int snakeLength) const {
    cout << "Score: " << score << endl;
    cout << "Snake Length: " << snakeLength << endl;
}

void Renderer::renderGrid(const GameState& state) const {
    auto food = state.getFood();
    auto poison = state.getPoison();
    
    for (int i = 0; i < GRID_SIZE; i++) {
        for (int j = 0; j < GRID_SIZE; j++) {
            pair<int, int> pos = {i, j};
            
            if (pos == food) {
                cout << FOOD_CHAR;
            } else if (pos == poison) {
                cout << POISON_CHAR;
            } else if (state.isSnakeAt(pos)) {
                cout << SNAKE_CHAR;
            } else {
                cout << EMPTY_CHAR;
            }
        }
        cout << endl;
    }
}

// Leaderboard implementation
void Leaderboard::addScore(int score) {
    lock_guard<mutex> lock(scoresMutex);
    scores.push_back(score);
    sort(scores.begin(), scores.end(), greater<int>());
    if (scores.size() > MAX_LEADERBOARD_SIZE) {
        scores.resize(MAX_LEADERBOARD_SIZE);
    }
}

void Leaderboard::display() const {
    lock_guard<mutex> lock(scoresMutex);
    cout << "\n===== Leaderboard =====" << endl;
    for (size_t i = 0; i < scores.size(); i++) {
        cout << i + 1 << ". " << scores[i] << endl;
    }
    cout << "=======================" << endl;
}

const vector<int>& Leaderboard::getScores() const {
    lock_guard<mutex> lock(scoresMutex);
    return scores;
}

// InputHandler implementation
InputHandler::InputHandler(GameState& state) 
    : gameState(state), shouldStop(false) {
    keymap = {{'d', 'r'}, {'a', 'l'}, {'w', 'u'}, {'s', 'd'}};
}

InputHandler::~InputHandler() {
    stop();
}

void InputHandler::start() {
    shouldStop = false;
    inputThread = thread(&InputHandler::inputLoop, this);
}

void InputHandler::stop() {
    shouldStop = true;
    if (inputThread.joinable()) {
        inputThread.join();
    }
}

void InputHandler::inputLoop() {
    while (!shouldStop && gameState.isRunning()) {
        char input = getchar();
        
        if (input == 'p') {
            gameState.setPaused(!gameState.isPaused());
        } else if (input == 'q') {
            gameState.setRunning(false);
            break;
        } else if (keymap.find(input) != keymap.end()) {
            gameState.setDirection(keymap[input]);
        }
    }
}

// GameUtils implementation
pair<int, int> GameUtils::generateFood(const GameState& state, const pair<int, int>& otherFood) {
    auto snake = state.getSnake();
    
    while (true) {
        pair<int, int> food = {rand() % GRID_SIZE, rand() % GRID_SIZE};
        
        if (!state.isSnakeAt(food) && food != otherFood) {
            return food;
        }
    }
}

pair<int, int> GameUtils::getNextHead(const pair<int, int>& current, char direction) {
    pair<int, int> next = current;
    
    switch (direction) {
        case 'r':
            next.second = (current.second + 1) % GRID_SIZE;
            break;
        case 'l':
            next.second = current.second == 0 ? GRID_SIZE - 1 : current.second - 1;
            break;
        case 'd':
            next.first = (current.first + 1) % GRID_SIZE;
            break;
        case 'u':
            next.first = current.first == 0 ? GRID_SIZE - 1 : current.first - 1;
            break;
    }
    
    return next;
}

int GameUtils::calculateSpeed(int foodEaten) {
    int reduced = BASE_SPEED - (foodEaten * SPEED_STEP);
    return max(MIN_SPEED, reduced);
}

bool GameUtils::isValidPosition(const pair<int, int>& pos) {
    return pos.first >= 0 && pos.first < GRID_SIZE && 
           pos.second >= 0 && pos.second < GRID_SIZE;
}

// SnakeGame implementation
SnakeGame::SnakeGame() {
    srand(time(nullptr));
}

SnakeGame::~SnakeGame() = default;

void SnakeGame::run() {
    terminalGuard = make_unique<TerminalGuard>();
    
    do {
        initializeGame();
        bool finished = playGame();
        
        if (finished) {
            leaderboard.addScore(gameState.getScore());
            leaderboard.display();
        }
        
    } while (askPlayAgain());
    
    cout << "\nThanks for playing! Goodbye." << endl;
}

void SnakeGame::initializeGame() {
    // Reset game state
    gameState.reset();
    
    // Generate initial food and poison
    auto food = GameUtils::generateFood(gameState);
    gameState.setFood(food);
    
    auto poison = GameUtils::generateFood(gameState, food);
    gameState.setPoison(poison);
    
    inputHandler = make_unique<InputHandler>(gameState);
    inputHandler->start();
}

bool SnakeGame::playGame() {
    renderer.clearScreen();
    
    auto snake = gameState.getSnake();
    pair<int, int> head = snake.back(); // Start from current head
    
    while (gameState.isRunning()) {
        if (gameState.isPaused()) {
            this_thread::sleep_for(chrono::milliseconds(100));
            continue;
        }
        
        head = GameUtils::getNextHead(head, gameState.getDirection());
        
        // Check collisions before moving
        if (gameState.isSnakeAt(head) || head == gameState.getPoison()) {
            renderer.showGameOver();
            inputHandler->stop();
            return true;
        }
        
        // Check if food is consumed
        bool foodEaten = (head == gameState.getFood());
        
        // Move snake
        gameState.addSnakeSegment(head);
        
        if (foodEaten) {
            gameState.addScore(SCORE_INCREMENT);
            
            // Generate new food
            auto newFood = GameUtils::generateFood(gameState, gameState.getPoison());
            gameState.setFood(newFood);
        } else {
            // Remove tail if no food eaten (snake doesn't grow)
            gameState.removeSnakeTail();
        }
        
        updatePoisonPosition();
        
        renderer.render(gameState);
        
        int speed = GameUtils::calculateSpeed(gameState.getScore() / SCORE_INCREMENT);
        this_thread::sleep_for(chrono::milliseconds(speed));
    }
    
    inputHandler->stop();
    return false;
}

bool SnakeGame::askPlayAgain() {
    char choice;
    cout << "\nDo you want to play again? (y/n): ";
    cin >> choice;
    return choice == 'y' || choice == 'Y';
}

void SnakeGame::updateGame() {
    // This method can be extended for additional game state updates
}

bool SnakeGame::checkCollisions() {
    auto snake = gameState.getSnake();
    if (snake.empty()) return false;
    
    auto head = snake.back();
    auto poison = gameState.getPoison();
    
    // Check self collision
    auto snakeCopy = snake;
    snakeCopy.pop_back(); // Remove head to check collision with body
    if (find(snakeCopy.begin(), snakeCopy.end(), head) != snakeCopy.end()) {
        return true;
    }
    
    // Check poison collision
    if (head == poison) {
        return true;
    }
    
    return false;
}

void SnakeGame::handleFoodConsumption() {
    auto snake = gameState.getSnake();
    if (snake.empty()) return;
    
    auto head = snake.back();
    auto food = gameState.getFood();
    
    if (head == food) {
        gameState.addScore(SCORE_INCREMENT);
        
        // Generate new food
        auto newFood = GameUtils::generateFood(gameState, gameState.getPoison());
        gameState.setFood(newFood);
        
        // Don't remove tail when food is eaten (snake grows)
    } else {
        gameState.removeSnakeTail();
    }
}

void SnakeGame::updatePoisonPosition() {
    gameState.incrementMoves();
    
    if (gameState.getMoves() % POISON_MOVE_INTERVAL == 0) {
        auto newPoison = GameUtils::generateFood(gameState, gameState.getFood());
        gameState.setPoison(newPoison);
    }
}