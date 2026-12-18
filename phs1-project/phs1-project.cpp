#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <cstring>
using namespace std;
// ============================================================================
//  CIRCUIT CASCADE  -  STARTER DATA (constants and tables only, no logic)
//  Paste this above main(). Do not change the values.
// ============================================================================

// ---------- Board ----------
const int ROWS = 8;
const int COLS = 8;
const int CELLS = ROWS * COLS;          // 64

// ---------- Tile types ----------
const int STRAIGHT = 0;
const int CORNER   = 1;
const int TEE      = 2;                 // T-junction
const int CROSS    = 3;
const int SOURCE   = 4;                 // fixed
const int BATTERY  = 5;                 // fixed
const int TILE_TYPES = 6;
const char TILE_CODE[TILE_TYPES] = { 'I', 'L', 'T', 'X', 'S', 'B' };

// ---------- Directions ----------
const int DIRS = 4;
const int UP = 0, RIGHT = 1, DOWN = 2, LEFT = 3;
const int ROW_STEP[DIRS] = { -1, 0, 1, 0 };
const int COL_STEP[DIRS] = { 0, 1, 0, -1 };
const char DIR_LETTER[DIRS] = { 'U', 'R', 'D', 'L' };

// Open sides of each tile at rotation 0, in the order UP, RIGHT, DOWN, LEFT.
// A tile with rotation rot is open toward dir when BASE_OPEN[type][(dir - rot + 4) % 4] is true.
const bool BASE_OPEN[TILE_TYPES][DIRS] = {
    { true,  false, true,  false },   // STRAIGHT (rotation 0 = vertical)
    { true,  true,  false, false },   // CORNER   (rotation 0 = up and right)
    { true,  true,  true,  false },   // TEE      (rotation 0 = closed on the left)
    { true,  true,  true,  true  },   // CROSS
    { true,  true,  true,  true  },   // SOURCE
    { true,  true,  true,  true  }    // BATTERY
};

// ---------- Random tiles: chance out of 100 for STRAIGHT, CORNER, TEE, CROSS ----------
const int GEN_WEIGHT[4] = { 30, 35, 25, 10 };

// ---------- Rules ----------
const int MAX_STAGES      = 10;         // at most 10 cascade stages after one move
const int MAX_MULTIPLIER  = 3;          // stage multiplier: 1, 2, then 3 at most
const int POINTS_PER_TILE = 10;
const int POINTS_BATTERY  = 100;
const int BONUS_PER_MOVE  = 10;         // victory bonus for each move left
const int START_TRIES     = 500;        // attempts to build a start board with no circuit

// ---------- Levels ----------
const int LEVELS = 3;
const char LEVEL_NAME[LEVELS][20] = { "First Spark", "Twin Cells", "Power Grid" };
const int LEVEL_MOVES[LEVELS]  = { 25, 22, 20 };
const int LEVEL_TARGET[LEVELS] = { 400, 1000, 1800 };
const int LEVEL_HINTS[LEVELS]  = { 3, 3, 2 };
// '?' = random tile, 'S' = source, 'B' = battery
const char LEVEL_LAYOUT[LEVELS][ROWS][COLS + 1] = {
    { "????????", "????????", "????????", "S??????B", "????????", "????????", "????????", "????????" },
    { "???????B", "????????", "????????", "????????", "S???????", "????????", "????????", "???????B" },
    { "B??????B", "????????", "????????", "???S????", "????????", "????????", "????????", "???B????" }
};

// ---------- High scores ----------
const int MAX_SCORES = 5;
const int NAME_SIZE  = 21;              // 20 characters + '\0'

// ---------- Text input ----------
const int LINE_SIZE  = 200;
const int MAX_TOKENS = 6;
const int TOKEN_SIZE = 20;

// ---------- Test boards (for testing only) ----------
// Set DEV_TEST to 1, 2, 3 or 4 to start every level with test board V1 to V4
// instead of random tiles. Set it back to 0 before you submit.
// Each cell is 2 characters: the tile code, then its rotation (0 to 3).
const int DEV_TEST = 0;
const char TEST_BOARD[4][ROWS][2 * COLS + 1] = {
    { // V1
        "I0I2I2L1T0T1L3X2",
        "T3L2I0L3L3L1T1L1",
        "I1L1I2T1L3X2T2L3",
        "S0I1I1I0I1I1I1B0",
        "L1L1T2X3L2X3L1L2",
        "T0L0I0I0L1T0X1L1",
        "I0L0I2L1L0I0I0I0",
        "L2I1X1T0L0L1I0L0" },
    { // V2
        "I0I2I2L1T0T1L3X2",
        "T3L2I0L3L3L1T1L1",
        "I1L1I2I1L3X2T2L3",
        "S0I1I1I0I1I1I1B0",
        "L1L1T2X3L2X3L1L2",
        "T0L0I0I0L1T0X1L1",
        "I0L0I2L1L0I0I0I0",
        "L2I1X1T0L0L1I0L0" },
    { // V3
        "L3T3L3L3I1L3B0L1",
        "I3X3T1X3L1I2I0X3",
        "I3X3L0I1L3I1I0L3",
        "S0I1I1I0I1I1T2T3",
        "I3T1T3L0L1T2I0X1",
        "I1L0T3L2T0I1I0I0",
        "I1L2L1T0I2I3I0X1",
        "T1T1I0T3L2I0B0L1" },
    { // V4
        "T0L3T0I3L2T1I3B0",
        "L2I3I2L3L2L1T2T2",
        "I3X1L3I0L1I2T2X1",
        "L3L3I2L1I3L0I3L0",
        "S0I1L1T1I0L1I2L3",
        "L1T2I0I2L2I1X1L2",
        "L3I1L3L2L0L3L1L3",
        "T1X2T3T3I1L3L1L2" }
};
// Entry Function for our Project
int main()
{
    // Naming functionality
    char rawName[::NAME_SIZE];
    char name[::NAME_SIZE];
    bool verified = false;
    while (!verified) {
        verified = true;
        cout << "Enter your name: ";
        // check to stop user from entering more than 20 characters
        if (!cin.getline(rawName, ::NAME_SIZE))
        {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Invalid name. Use 1 to 20 letters, digits or spaces, with at least one letter." << endl;
            verified = false;
            continue;
        }
        // Code to trim starting and trailing spaces
        /*
        Keep track of actual start and ending of the name, and then write the name in name array from rawName from start to end
        */
        int start = 0;
        int len = strlen(rawName);
        int end = len - 1;
        while (start < len && rawName[start] == ' ')
            start++;
        while (end > start && rawName[end] == ' ')
            end--;
        int writeI = 0;
        while (start <= end)
        {
            name[writeI] = rawName[start];
            start++;
            writeI++;
        }
        name[writeI] = '\0';
        int letterCount = 0;
        // Check for name rules
        for (int i = 0; name[i] != '\0'; i++)
        {
            // Each variable tracking the character
            char ch = name[i];
            bool isLetter = (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z');
            bool isDigit = (ch >= '0' && ch <= '9');
            bool isSpace = (ch == ' ');
            if (!isLetter && !isDigit && !isSpace)
            {
                verified = false;
                break;
            }
            if (isLetter)
            {
                letterCount++;
            }
        }
        if(!(letterCount > 0))
            verified = false;
        // verified == false show error prompt
        if (!verified)
            cout << "Invalid name. Use 1 to 20 letters, digits or spaces, with at least one letter." << endl;
    }
    cout << "Welcome, " << name << "!" << endl;
    return 0;
}

