#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <cctype>
#include <stdexcept>

// ---------------------------------------------------------------------------
// Tile symbols
// ---------------------------------------------------------------------------
namespace Tiles {
    const char EMPTY = ' ';           // nothing there (you can walk)
    const char WALL = '#';            // you can't walk through walls
    const char PLAYER = '@';          // that's you!
    const char GOAL = 'X';            // reach this to win
    const char KEY = 'K';             // pick up to open doors
    const char DOOR = 'L';           // need a key to open (L = Locked)
    const char ENEMY = 'E';           // fight to get past
    const char HEALTH_POTION = 'H';   // drink to get more health
    const char STRENGTH_POTION = 'S'; // drink to hit harder
    const char DEFENSE_POTION = 'G';  // drink to take less damage (G = Guard)
}

// ---------------------------------------------------------------------------
// Player
// ---------------------------------------------------------------------------
class Player {
public:
    Player() : health(100), strength(10), defense(5), keys(0) {}

    int getHealth() const { return health; }
    int getStrength() const { return strength; }
    int getDefense() const { return defense; }
    int getKeys() const { return keys; }

    void setHealth(int value) { health = value; }
    void addHealth(int amount) { health += amount; }
    void addStrength(int amount) { strength += amount; }
    void addDefense(int amount) { defense += amount; }
    void addKey() { keys++; }

    /** Use one key; returns false if we have no keys. */
    bool useKey() {
        if (keys <= 0) return false;
        keys--;
        return true;
    }

    bool isAlive() const { return health > 0; }

private:
    int health;
    int strength;
    int defense;
    int keys;
};

// ---------------------------------------------------------------------------
// Dungeon
// ---------------------------------------------------------------------------
class Dungeon {
public:
    /** Create an empty dungeon of the given size. */
    Dungeon(int rows, int cols) : playerRow(0), playerCol(0) {
        if (rows <= 0 || cols <= 0)
            throw std::invalid_argument("Rows and columns must be positive.");
        grid.resize(rows, std::string(cols, Tiles::EMPTY));
    }

    /** Build dungeon from a grid of characters; finds '@' and uses it as start. */
    Dungeon(const std::vector<std::string>& gridIn) : grid(gridIn), playerRow(0), playerCol(0) {
        if (grid.empty())
            throw std::invalid_argument("Grid cannot be empty.");
        const size_t numCols = grid[0].size();
        for (const auto& row : grid) {
            if (row.size() != numCols)
                throw std::invalid_argument("All rows must have the same length.");
        }
        for (size_t r = 0; r < grid.size(); r++) {
            for (size_t c = 0; c < grid[r].size(); c++) {
                if (grid[r][c] == Tiles::PLAYER) {
                    playerRow = static_cast<int>(r);
                    playerCol = static_cast<int>(c);
                    grid[r][c] = Tiles::EMPTY;  // player is drawn separately
                    return;
                }
            }
        }
    }

    int getRows() const { return static_cast<int>(grid.size()); }
    int getCols() const { return static_cast<int>(grid[0].size()); }

    char getCell(int row, int col) const {
        if (!isInBounds(row, col)) return Tiles::WALL;
        return grid[row][col];
    }

    void setCell(int row, int col, char tile) {
        if (isInBounds(row, col)) grid[row][col] = tile;
    }

    int getPlayerRow() const { return playerRow; }
    int getPlayerCol() const { return playerCol; }

    void setPlayerPosition(int row, int col) {
        if (isInBounds(row, col)) {
            playerRow = row;
            playerCol = col;
        }
    }

    bool isInBounds(int row, int col) const {
        return row >= 0 && row < getRows() && col >= 0 && col < getCols();
    }

    /** Copy of this dungeon for a new game (so we don't modify the original). */
    Dungeon cloneForPlay() const {
        Dungeon copy(grid);
        copy.setPlayerPosition(playerRow, playerCol);
        return copy;
    }

private:
    std::vector<std::string> grid;
    int playerRow;
    int playerCol;
};

// ---------------------------------------------------------------------------
// Game
// ---------------------------------------------------------------------------
enum class GameResult { InProgress, Victory, GameOver };

// Fixed stats for a single enemy encounter
namespace EnemyStats {
    const int HEALTH = 20;
    const int STRENGTH = 8;
    const int DEFENSE = 2;
}

// How much each potion type adds
namespace PotionBonus {
    const int HEALTH = 10;
    const int STRENGTH = 5;
    const int DEFENSE = 5;
}

class Game {
public:
    explicit Game(Dungeon dungeon) : dungeon_(std::move(dungeon)), result_(GameResult::InProgress) {}

    /** Draw the dungeon grid (with @ at player) and hero stats. */
    void display() const {
        const int rows = dungeon_.getRows();
        const int cols = dungeon_.getCols();
        const int playerRow = dungeon_.getPlayerRow();
        const int playerCol = dungeon_.getPlayerCol();

        for (int r = 0; r < rows; r++) {
            for (int c = 0; c < cols; c++) {
                if (r == playerRow && c == playerCol)
                    std::cout << Tiles::PLAYER;
                else
                    std::cout << dungeon_.getCell(r, c);
            }
            std::cout << '\n';
        }
        std::cout << "Hero - HP: " << player_.getHealth()
            << " | Str: " << player_.getStrength()
            << " | Def: " << player_.getDefense()
            << " | Keys: " << player_.getKeys() << '\n';
    }

    /** Parse input as a direction and attempt to move that way. */
    void processMove(const std::string& input) {
        std::string direction = normalizeDirection(input);
        if (direction.empty()) return;

        int rowDelta = 0;
        int colDelta = 0;
        if (direction == "left")  colDelta = -1;
        else if (direction == "right") colDelta = 1;
        else if (direction == "up")    rowDelta = -1;
        else if (direction == "down")  rowDelta = 1;

        tryMove(rowDelta, colDelta);
    }

    GameResult getResult() const { return result_; }

    /** Turn "Left", "L", " left " etc. into "left"; invalid input → "". */
    static std::string normalizeDirection(const std::string& input) {
        std::string trimmed;
        for (char ch : input) {
            if (!std::isspace(static_cast<unsigned char>(ch)))
                trimmed += static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        }
        if (trimmed == "left" || trimmed == "l") return "left";
        if (trimmed == "right" || trimmed == "r") return "right";
        if (trimmed == "up" || trimmed == "u") return "up";
        if (trimmed == "down" || trimmed == "d") return "down";
        return "";
    }

    static bool isValidDirection(const std::string& input) {
        return !normalizeDirection(input).empty();
    }

private:
    /** Damage = attacker strength minus defender defense; minimum 0. */
    static int damageDealt(int attackerStrength, int defenderDefense) {
        int damage = attackerStrength - defenderDefense;
        return damage > 0 ? damage : 0;
    }

    /** Turn-based fight: player and enemy alternate. Returns true if player wins. */
    bool runBattle() {
        int enemyHealth = EnemyStats::HEALTH;
        const int enemyStr = EnemyStats::STRENGTH;
        const int enemyDef = EnemyStats::DEFENSE;

        int playerHealth = player_.getHealth();
        const int playerStr = player_.getStrength();
        const int playerDef = player_.getDefense();

        while (true) {
            // Player's turn
            int damage = damageDealt(playerStr, enemyDef);
            enemyHealth -= damage;
            std::cout << "You attack! Enemy takes " << damage << " damage. Enemy HP: "
                << (enemyHealth > 0 ? enemyHealth : 0) << '\n';
            if (enemyHealth <= 0) {
                player_.setHealth(playerHealth);
                return true;
            }

            // Enemy's turn
            damage = damageDealt(enemyStr, playerDef);
            playerHealth -= damage;
            std::cout << "Enemy attacks! You take " << damage << " damage. Your HP: "
                << (playerHealth > 0 ? playerHealth : 0) << '\n';
            if (playerHealth <= 0)
                return false;
        }
    }

    /**
     * Try to move one step by (rowDelta, colDelta).
     * Handles walls, doors, keys, potions, enemies, goal.
     * Returns true if the move was valid (and possibly game-ending).
     */
    bool tryMove(int rowDelta, int colDelta) {
        const int newRow = dungeon_.getPlayerRow() + rowDelta;
        const int newCol = dungeon_.getPlayerCol() + colDelta;

        if (!dungeon_.isInBounds(newRow, newCol))
            return false;

        const char cell = dungeon_.getCell(newRow, newCol);

        if (cell == Tiles::WALL) {
            std::cout << "You cannot walk through walls.\n";
            return false;
        }

        if (cell == Tiles::DOOR) {
            if (!player_.useKey()) {
                std::cout << "The door is locked. You need a key.\n";
                return false;
            }
            std::cout << "You used a key and opened the door.\n";
            dungeon_.setCell(newRow, newCol, Tiles::EMPTY);
            dungeon_.setPlayerPosition(newRow, newCol);
            return true;
        }

        if (cell == Tiles::EMPTY) {
            std::cout << "You move forward.\n";
            dungeon_.setPlayerPosition(newRow, newCol);
            return true;
        }

        if (cell == Tiles::KEY) {
            player_.addKey();
            std::cout << "You picked up a key!\n";
            dungeon_.setCell(newRow, newCol, Tiles::EMPTY);
            dungeon_.setPlayerPosition(newRow, newCol);
            return true;
        }

        if (cell == Tiles::HEALTH_POTION) {
            player_.addHealth(PotionBonus::HEALTH);
            std::cout << "You drank a health potion! Health +" << PotionBonus::HEALTH << ".\n";
            dungeon_.setCell(newRow, newCol, Tiles::EMPTY);
            dungeon_.setPlayerPosition(newRow, newCol);
            return true;
        }

        if (cell == Tiles::STRENGTH_POTION) {
            player_.addStrength(PotionBonus::STRENGTH);
            std::cout << "You drank a strength potion! Strength +" << PotionBonus::STRENGTH << ".\n";
            dungeon_.setCell(newRow, newCol, Tiles::EMPTY);
            dungeon_.setPlayerPosition(newRow, newCol);
            return true;
        }

        if (cell == Tiles::DEFENSE_POTION) {
            player_.addDefense(PotionBonus::DEFENSE);
            std::cout << "You drank a defense potion! Defense +" << PotionBonus::DEFENSE << ".\n";
            dungeon_.setCell(newRow, newCol, Tiles::EMPTY);
            dungeon_.setPlayerPosition(newRow, newCol);
            return true;
        }

        if (cell == Tiles::ENEMY) {
            std::cout << "An enemy blocks your path! Battle!\n";
            if (!runBattle()) {
                result_ = GameResult::GameOver;
                std::cout << "You have been defeated. Game Over.\n";
                return true;
            }
            std::cout << "You won the battle!\n";
            dungeon_.setCell(newRow, newCol, Tiles::EMPTY);
            dungeon_.setPlayerPosition(newRow, newCol);
            return true;
        }

        if (cell == Tiles::GOAL) {
            result_ = GameResult::Victory;
            std::cout << "You reached the goal! Victory!\n";
            dungeon_.setPlayerPosition(newRow, newCol);
            return true;
        }

        return false;
    }

    Dungeon dungeon_;
    Player player_;
    GameResult result_;
};

// ---------------------------------------------------------------------------
// Level Editor
// ---------------------------------------------------------------------------
class LevelEditor {
public:
    /** Run the editor loop: add objects or save and return to menu. */
    void run() {
        int rows = 0, cols = 0;
        promptGridSize(rows, cols);
        Dungeon dungeon(rows, cols);

        while (true) {
            std::cout << "\n1) Add an object\n2) Save dungeon\nChoice: ";
            std::string line;
            if (!std::getline(std::cin, line)) break;

            std::string choice = trimAndCollapse(line);
            if (choice == "1") {
                addObject(dungeon);
            }
            else if (choice == "2") {
                saveDungeon(dungeon);
                std::cout << "Dungeon saved. Returning to main menu.\n";
                return;
            }
            else {
                std::cout << "Invalid choice. Enter 1 or 2.\n";
            }
        }
    }

    std::vector<std::pair<std::string, Dungeon>> getSavedDungeons() const {
        return savedDungeons;
    }

private:
    /** Remove spaces; used for menu input. */
    static std::string trimAndCollapse(const std::string& input) {
        std::string result;
        for (char ch : input) {
            if (!std::isspace(static_cast<unsigned char>(ch)))
                result += ch;
        }
        return result;
    }

    /** Ask for rows and columns until user enters valid numbers (1–100). */
    void promptGridSize(int& rows, int& cols) {
        const int maxSize = 100;
        while (true) {  // keep asking until we get a valid number
            std::cout << "Enter number of rows: ";
            std::string line;
            if (!std::getline(std::cin, line)) continue;
            std::istringstream iss(line);
            if (!(iss >> rows) || rows <= 0 || rows > maxSize) {
                std::cout << "Invalid input. Enter a positive number (e.g. 5).\n";
                continue;
            }
            break;
        }
        while (true) {  // keep asking until we get a valid number
            std::cout << "Enter number of columns: ";
            std::string line;
            if (!std::getline(std::cin, line)) continue;
            std::istringstream iss(line);
            if (!(iss >> cols) || cols <= 0 || cols > maxSize) {
                std::cout << "Invalid input. Enter a positive number (e.g. 6).\n";
                continue;
            }
            break;
        }
    }

    /** Draw the dungeon with row/column numbers (1-based for the user). */
    void displayEditorGrid(const Dungeon& dungeon) const {
        const int numRows = dungeon.getRows();
        const int numCols = dungeon.getCols();
        const int rowLabelWidth = (numRows >= 10) ? 2 : 1;

        // Column headers: 1 2 3 ...
        std::cout << std::string(rowLabelWidth, ' ');
        for (int c = 0; c < numCols; c++)
            std::cout << ' ' << (c + 1);
        std::cout << '\n';

        for (int r = 0; r < numRows; r++) {
            std::cout << std::setw(rowLabelWidth) << (r + 1);
            for (int c = 0; c < numCols; c++)
                std::cout << ' ' << dungeon.getCell(r, c);
            std::cout << '\n';
        }
    }

    /** Show object menu and return 1–10 for tile type, or -1 if invalid. */
    static int objectMenuChoice() {
        std::cout << "Select object by number or name:\n"
            << " 1) Empty space  2) Wall  3) Player  4) Goal  5) Key\n"
            << " 6) Locked door 7) Enemy 8) Health potion 9) Strength potion 10) Defense potion\nChoice: ";
        std::string line;
        if (!std::getline(std::cin, line)) return -1;

        std::string s;
        for (char ch : line) {
            if (!std::isspace(static_cast<unsigned char>(ch)))
                s += static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        }
        if (s.empty()) return -1;

        if (s == "1" || s == "empty" || s == "emptyspace" || s == "space") return 1;
        if (s == "2" || s == "wall" || s == "walls") return 2;
        if (s == "3" || s == "player") return 3;
        if (s == "4" || s == "goal") return 4;
        if (s == "5" || s == "key" || s == "keys") return 5;
        if (s == "6" || s == "door" || s == "locked" || s == "lockeddoor") return 6;
        if (s == "7" || s == "enemy" || s == "enemies") return 7;
        if (s == "8" || s == "health" || s == "healthpotion" || s == "hp") return 8;
        if (s == "9" || s == "strength" || s == "strengthpotion" || s == "str") return 9;
        if (s == "10" || s == "defense" || s == "defensepotion" || s == "def") return 10;
        return -1;
    }

    /** Parse "row col" (1-based). Returns true and sets r, c (0-based) if valid. */
    static bool parseCoordinates(const std::string& input, int numRows, int numCols, int& r, int& c) {
        std::istringstream iss(input);
        int rowNum = 0, colNum = 0;
        if (!(iss >> rowNum >> colNum)) return false;
        if (rowNum < 1 || rowNum > numRows || colNum < 1 || colNum > numCols) return false;
        r = rowNum - 1;
        c = colNum - 1;
        return true;
    }

    /** Map menu choice 1–10 to tile character. */
    static char choiceToTile(int choice) {
        switch (choice) {
        case 1:  return Tiles::EMPTY;
        case 2:  return Tiles::WALL;
        case 3:  return Tiles::PLAYER;
        case 4:  return Tiles::GOAL;
        case 5:  return Tiles::KEY;
        case 6:  return Tiles::DOOR;
        case 7:  return Tiles::ENEMY;
        case 8:  return Tiles::HEALTH_POTION;
        case 9:  return Tiles::STRENGTH_POTION;
        case 10: return Tiles::DEFENSE_POTION;
        default: return Tiles::EMPTY;
        }
    }

    /** Check if the user typed "stop" (ignoring spaces and case). */
    static bool isStopCommand(const std::string& line) {
        std::string s;
        for (char ch : line) {
            if (!std::isspace(static_cast<unsigned char>(ch)))
                s += static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        }
        return s == "stop";
    }

    /** Let user pick a tile type and place it. For walls, keep asking for coordinates until user types "stop". */
    void addObject(Dungeon& dungeon) {
        int choice = objectMenuChoice();
        if (choice < 1 || choice > 10) {
            std::cout << "Invalid choice. Try again.\n";
            return;
        }

        char tile = choiceToTile(choice);

        if (choice == 2) {
            // Wall: keep asking for coordinates until they type "stop"
            while (true) {
                displayEditorGrid(dungeon);
                std::cout << "Enter row and column for a wall (e.g. 2 3), or type 'stop' when done: ";
                std::string line;
                if (!std::getline(std::cin, line)) return;
                if (isStopCommand(line)) break;

                int row = 0, col = 0;
                if (!parseCoordinates(line, dungeon.getRows(), dungeon.getCols(), row, col)) {
                    std::cout << "Invalid coordinates. Use two numbers (row column) or type 'stop'.\n";
                    continue;
                }
                dungeon.setCell(row, col, Tiles::WALL);
                std::cout << "Wall placed.\n";
            }
            std::cout << "Finished placing walls.\n";
            return;
        }

        // Any other object: one coordinate, then back to menu
        displayEditorGrid(dungeon);
        std::cout << "Enter row and column (e.g. 2 3): ";
        std::string line;
        if (!std::getline(std::cin, line)) return;

        int row = 0, col = 0;
        if (!parseCoordinates(line, dungeon.getRows(), dungeon.getCols(), row, col)) {
            std::cout << "Invalid coordinates. Use two numbers: row column (1-based).\n";
            return;
        }

        dungeon.setCell(row, col, tile);
        if (tile == Tiles::PLAYER)
            dungeon.setPlayerPosition(row, col);

        std::cout << "Object placed.\n";
        displayEditorGrid(dungeon);
    }

    /** Ask for a name, then store a copy of the dungeon in savedDungeons. */
    void saveDungeon(Dungeon dungeon) {
        std::cout << "Enter a name for this dungeon: ";
        std::string name;
        if (!std::getline(std::cin, name)) return;

        // Trim leading and trailing spaces
        while (!name.empty() && std::isspace(static_cast<unsigned char>(name.back())))
            name.pop_back();
        while (!name.empty() && std::isspace(static_cast<unsigned char>(name.front())))
            name.erase(0, 1);

        if (name.empty()) {
            std::cout << "Name cannot be empty. Using 'Unnamed Dungeon'.\n";
            name = "Unnamed Dungeon";
        }

        // When saving, we put '@' back in the grid at player position
        const int playerRow = dungeon.getPlayerRow();
        const int playerCol = dungeon.getPlayerCol();
        dungeon.setCell(playerRow, playerCol, Tiles::PLAYER);

        // Build a grid copy so the Dungeon constructor can find '@'
        std::vector<std::string> grid(dungeon.getRows());
        for (int r = 0; r < dungeon.getRows(); r++) {
            grid[r].resize(dungeon.getCols());
            for (int c = 0; c < dungeon.getCols(); c++)
                grid[r][c] = dungeon.getCell(r, c);
        }

        savedDungeons.push_back({ name, Dungeon(grid) });
        std::cout << "Dungeon \"" << name << "\" saved.\n";
    }

    std::vector<std::pair<std::string, Dungeon>> savedDungeons;
};

// ---------------------------------------------------------------------------
// Main
// ---------------------------------------------------------------------------
static std::vector<std::string> tutorialGrid() {
    return {
        "#######",
        "#  K  #",
        "# @ #L#",
        "#   X #",
        "#######"
    };
}

static std::vector<std::string> level1Grid() {
    return {
        "   #####  ",
        " ###   ###",
        " #  E#  H#",
        " #   ##X##",
        " #K  @#L##",
        " #########"
    };
}

// ---------------------------------------------------------------------------
// Main Menu Helpers
// ---------------------------------------------------------------------------

/** Run the play loop: show map, read direction, process move until win/lose/quit. */
static void runGameLoop(Game& game) {
    while (game.getResult() == GameResult::InProgress) {
        game.display();
        std::cout << "Enter move (Left/L, Right/R, Up/U, Down/D): ";

        std::string input;
        if (!std::getline(std::cin, input)) break;
        if (input.empty()) continue;

        if (!Game::isValidDirection(input)) {
            std::cout << "Invalid direction. Use Left/L, Right/R, Up/U, or Down/D.\n";
            continue;
        }
        game.processMove(input);
    }
}

/** Ask for main menu choice; returns 1 = play, 2 = editor, 3 = exit. */
static int getMainMenuChoice() {
    while (true) {  // keep showing the menu until they pick 1, 2, or 3
        std::cout << "\n1) Enter a dungeon\n2) Design a dungeon\n3) Exit\nChoice: ";
        std::string line;
        if (!std::getline(std::cin, line)) return 3;

        std::string trimmed;
        for (char ch : line) {
            if (!std::isspace(static_cast<unsigned char>(ch))) trimmed += ch;
        }
        if (trimmed == "1") return 1;
        if (trimmed == "2") return 2;
        if (trimmed == "3") return 3;
        std::cout << "Invalid input. Enter 1, 2, or 3.\n";
    }
}

/** Ask user to pick dungeon by number (1 to count). Returns 0-based index or -1. */
static int getDungeonChoice(int dungeonCount) {
    while (true) {  // keep asking until they type a number between 1 and dungeonCount
        std::cout << "Enter the number of the dungeon to play: ";
        std::string line;
        if (!std::getline(std::cin, line)) return -1;

        std::istringstream iss(line);
        int number = 0;
        if (!(iss >> number) || number < 1 || number > dungeonCount) {
            std::cout << "Invalid input. Enter a number between 1 and " << dungeonCount << ".\n";
            continue;
        }
        return number - 1;  // convert to 0-based index
    }
}

int main() {
    std::cout << "Welcome to Magic Tower: Revenge of the Warlock Part VII\n\n";

    LevelEditor editor;
    std::vector<std::pair<std::string, Dungeon>> preloadedDungeons = {
        { "Tutorial", Dungeon(tutorialGrid()) },
        { "The First Floor", Dungeon(level1Grid()) }
    };

    while (true) {
        const int menuChoice = getMainMenuChoice();

        if (menuChoice == 3) {
            std::cout << "Thanks for playing!\n";
            break;
        }

        if (menuChoice == 2) {
            editor.run();
            continue;
        }

        // Choice 1: play a dungeon — build list = preloaded + user-saved
        std::vector<std::pair<std::string, Dungeon>> allDungeons = preloadedDungeons;
        for (const auto& nameAndDungeon : editor.getSavedDungeons())
            allDungeons.push_back(nameAndDungeon);

        if (allDungeons.empty()) {
            std::cout << "No dungeons available. Design one first!\n";
            continue;
        }

        std::cout << "\nDungeons:\n";
        for (size_t i = 0; i < allDungeons.size(); i++)
            std::cout << " " << (i + 1) << ") " << allDungeons[i].first << '\n';

        const int selectedIndex = getDungeonChoice(static_cast<int>(allDungeons.size()));
        if (selectedIndex < 0) continue;

        // Clone so we don't modify the original (e.g. for replay)
        Game game(allDungeons[selectedIndex].second.cloneForPlay());
        runGameLoop(game);

        if (game.getResult() == GameResult::GameOver || game.getResult() == GameResult::Victory)
            std::cout << "Returning to main menu.\n";
    }

    return 0;
}