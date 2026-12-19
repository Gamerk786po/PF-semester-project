#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <iomanip>
#include <ctime>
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
const int CORNER = 1;
const int TEE = 2;                 // T-junction
const int CROSS = 3;
const int SOURCE = 4;                 // fixed
const int BATTERY = 5;                 // fixed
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
    { true,  true,  true,  true },   // CROSS
    { true,  true,  true,  true },   // SOURCE
    { true,  true,  true,  true }    // BATTERY
};

// ---------- Random tiles: chance out of 100 for STRAIGHT, CORNER, TEE, CROSS ----------
const int GEN_WEIGHT[4] = { 30, 35, 25, 10 };

// ---------- Rules ----------
const int MAX_STAGES = 10;         // at most 10 cascade stages after one move
const int MAX_MULTIPLIER = 3;          // stage multiplier: 1, 2, then 3 at most
const int POINTS_PER_TILE = 10;
const int POINTS_BATTERY = 100;
const int BONUS_PER_MOVE = 10;         // victory bonus for each move left
const int START_TRIES = 500;        // attempts to build a start board with no circuit

// ---------- Levels ----------
const int LEVELS = 3;
const char LEVEL_NAME[LEVELS][20] = { "First Spark", "Twin Cells", "Power Grid" };
const int LEVEL_MOVES[LEVELS] = { 25, 22, 20 };
const int LEVEL_TARGET[LEVELS] = { 400, 1000, 1800 };
const int LEVEL_HINTS[LEVELS] = { 3, 3, 2 };
// '?' = random tile, 'S' = source, 'B' = battery
const char LEVEL_LAYOUT[LEVELS][ROWS][COLS + 1] = {
    { "????????", "????????", "????????", "S??????B", "????????", "????????", "????????", "????????" },
    { "???????B", "????????", "????????", "????????", "S???????", "????????", "????????", "???????B" },
    { "B??????B", "????????", "????????", "???S????", "????????", "????????", "????????", "???B????" }
};

// ---------- High scores ----------
const int MAX_SCORES = 5;
const int NAME_SIZE = 21;              // 20 characters + '\0'

// ---------- Text input ----------
const int LINE_SIZE = 200;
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
const char RESET[] = "\033[0m";
const char CYAN[] = "\033[36m";
const char MAGENTA[] = "\033[45;97m";
const char BLUE[] = "\033[44;97m";
const char YELLOW[] = "\033[33m";
const char GRAY[] = "\033[90m";
const char RED[] = "\033[31m";
// Entry Function for our Project
int main()
{
    //system("");
    // Arrays to store the highscore table
    char hsName[MAX_SCORES][NAME_SIZE];
    int hsScore[MAX_SCORES];
    int hsLevel[MAX_SCORES];
    int hsCount = 0;

    // Naming functionality
    char rawName[NAME_SIZE];
    char name[NAME_SIZE];
    bool verified = false;
    while (!verified) {
        verified = true;
        cout << "Enter your name: ";
        // check to stop user from entering more than 20 characters
        if (!cin.getline(rawName, NAME_SIZE))
        {
            if (cin.eof()) {
                return 0;
            }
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
        int len = (int)strlen(rawName);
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
        if (!(letterCount > 0))
            verified = false;
        // verified == false show error prompt
        if (!verified)
            cout << "Invalid name. Use 1 to 20 letters, digits or spaces, with at least one letter." << endl;
    }

    cout << "Welcome, " << name << "!" << endl;
    cout << endl;

    char line[LINE_SIZE];
    int menuChoice = -1;
    bool menuExit = false;
    bool exitLoopMenu = false;

    while (!menuExit) {
        cout << "MAIN MENU" << endl;
        cout << "  1  Play a level" << endl;
        cout << "  2  How to play" << endl;
        cout << "  3  High scores" << endl;
        cout << "  0  Exit" << endl;

        // menuChoice check
        while (true)
        {
            cout << "Choice: ";
            // In case of longer input
            if (!cin.getline(line, LINE_SIZE))
            {
                if (cin.eof()) {
                    return 0;
                }
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Please type a number." << endl;
                continue;
            }

            // Ignoring the starting and trailing spaces
            int len = (int)strlen(line);
            int start = 0;
            while (start < len && line[start] == ' ')
                start++;
            int end = len - 1;
            while (end >= start && line[end] == ' ')
                end--;

            if (end < start) {
                cout << "Please type a number." << endl;
                continue;
            }
            // allDigits check
            bool allDigits = true;
            for (int i = start; i <= end; i++) {
                if (line[i] < '0' || line[i] > '9') {
                    allDigits = false;
                    break;
                }
            }

            if (!allDigits) {
                cout << "Please type a number." << endl;
                continue;
            }
            // Extracting the value from the line input
            int val = 0;
            for (int i = start; i <= end; i++) {
                val = val * 10 + (line[i] - '0');
                if (val > 3)
                    break;
            }

            if (val < 0 || val > 3) {
                cout << "Please choose a number from 0 to 3." << endl;
                continue;
            }

            menuChoice = val;
            break;
        }

        switch (menuChoice) {
        case 0:
            menuExit = true;
            break;
        case 1: {
            // Level menu loop
            int levelChoice = -1;
            exitLoopMenu = false;
            while (!exitLoopMenu)
            {
                cout << "CHOOSE A LEVEL" << endl;
                for (int i = 0; i < LEVELS; i++) {
                    cout << "  " << (i + 1) << "  "
                        << left << setw(13) << LEVEL_NAME[i]
                        << "  moves " << setw(2) << LEVEL_MOVES[i]
                        << "  target " << setw(4) << LEVEL_TARGET[i]
                        << "  hints " << LEVEL_HINTS[i] << endl;
                }
                cout << "  0  Back\n";

                // levelChoice check
                while (true)
                {
                    cout << "Choice: ";
                    // Check for longer input
                    if (!cin.getline(line, LINE_SIZE))
                    {
                        if (cin.eof()) {
                            return 0;
                        }
                        cin.clear();
                        cin.ignore(10000, '\n');
                        cout << "Please type a number." << endl;
                        continue;
                    }
                    // Ignoring the starting and trailing spaces
                    int len = (int)strlen(line);
                    int start = 0;
                    while (start < len && line[start] == ' ')
                        start++;
                    int end = len - 1;
                    while (end >= start && line[end] == ' ')
                        end--;

                    if (end < start) {
                        cout << "Please type a number." << endl;
                        continue;
                    }
                    // allDigitCheck
                    bool allDigits = true;
                    for (int i = start; i <= end; i++) {
                        if (line[i] < '0' || line[i] > '9') {
                            allDigits = false;
                            break;
                        }
                    }

                    if (!allDigits) {
                        cout << "Please type a number." << endl;
                        continue;
                    }
                    // Extractung the value from input
                    int val = 0;
                    for (int i = start; i <= end; i++) {
                        val = val * 10 + (line[i] - '0');
                        if (val > LEVELS)
                            break;
                    }

                    if (val < 0 || val > LEVELS) {
                        cout << "Please choose a number from 0 to " << LEVELS << "." << endl;
                        continue;
                    }

                    levelChoice = val;
                    break;
                }

                if (levelChoice == 0) {
                    exitLoopMenu = true;
                }
                else
                {
                    srand((unsigned)time(0));
                    int lvl = levelChoice - 1;

                    // The arrays to draw the board
                    int tileType[ROWS][COLS];
                    int tileRot[ROWS][COLS];
                    bool fixedTile[ROWS][COLS];
                    bool powered[ROWS][COLS];

                    // Level variables
                    int score = 0;
                    int movesLeft = LEVEL_MOVES[lvl];
                    int maxMoves = LEVEL_MOVES[lvl];
                    int hintsLeft = LEVEL_HINTS[lvl];
                    int targetScore = LEVEL_TARGET[lvl];

                    // Fix all tiles power and fixed to false
                    for (int r = 0; r < ROWS; r++) {
                        for (int c = 0; c < COLS; c++) {
                            powered[r][c] = false;
                            fixedTile[r][c] = false;
                        }
                    }
                    int attempts = 0;
                    int maxAttempts = 500;
                    bool circuit = true;
                    int srcR, srcC;
                    while (attempts < maxAttempts && circuit) {
                        attempts++;
                        circuit = false;
                        // draw the board based on the constant LEVELLAYOUT
                        for (int i = 0; i < ROWS; i++)
                        {
                            // Fix all tiles power and fixed to false
                            for (int r = 0; r < ROWS; r++) 
                            {
                                for (int c = 0; c < COLS; c++) 
                                {
                                    powered[r][c] = false;
                                }
                            }
                            for (int j = 0; j < COLS; j++)
                            {
                                char layoutCh = LEVEL_LAYOUT[lvl][i][j];
                                if (layoutCh == 'S')
                                {
                                    tileType[i][j] = SOURCE;
                                    tileRot[i][j] = 0;
                                    fixedTile[i][j] = true;
                                    powered[i][j] = true;
                                    srcR = i;
                                    srcC = j;
                                }
                                else if (layoutCh == 'B')
                                {
                                    tileType[i][j] = BATTERY;
                                    tileRot[i][j] = 0;
                                    fixedTile[i][j] = true;
                                }
                                else
                                {
                                    int random = rand() % 100;
                                    int type = STRAIGHT;
                                    int commulative = 0;
                                    for (int k = 0; k < 4; k++)
                                    {
                                        commulative += GEN_WEIGHT[k];
                                        if (random < commulative)
                                        {
                                            type = k;
                                            break;
                                        }
                                    }
                                    tileType[i][j] = type;
                                    tileRot[i][j] = rand() % 4;
                                }
                            }
                        }
                        // DUPLICATE no 1 network check
                        int queue[COLS * ROWS][2];
                        // Steps to move around a cell
                        const int rSteps[DIRS] = { -1,  0,  1,  0 };
                        const int cSteps[DIRS] = { 0,  1,  0, -1 };
                        // tail represent start and head represent the end
                        int head = 0, tail = 0;
                        queue[tail][0] = srcR;
                        queue[tail][1] = srcC;
                        tail++;
                        // first cell in queue is source
                        while (head < tail)
                        {
                            int r = queue[head][0];
                            int c = queue[head][1];
                            head++;
                            for (int d = 0; d < DIRS; d++)
                            {
                                int newR = rSteps[d] + r;
                                int newC = cSteps[d] + c;
                                // continue if newR or newC is out of bounds or already powered
                                if (newR < 0 || newR >= ROWS || newC < 0 || newC >= COLS)
                                    continue;
                                if (powered[newR][newC])
                                    continue;
                                // opposite of current direction
                                int opposite = (d + 2) % DIRS;
                                bool curOpen = BASE_OPEN[tileType[r][c]][(d - tileRot[r][c] + 4) % 4];
                                bool newOpen = BASE_OPEN[tileType[newR][newC]][(opposite - tileRot[newR][newC] + 4) % 4];
                                if (curOpen && newOpen)
                                {
                                    powered[newR][newC] = true;
                                    queue[tail][0] = newR;
                                    queue[tail][1] = newC;
                                    tail++;
                                }
                            }
                        }
                        // count poweredCells
                        int poweredTiles = 0;
                        int poweredBatteries = 0;
                        for (int i = 0; i < ROWS; i++)
                        {
                            for (int j = 0; j < COLS; j++)
                            {
                                if (powered[i][j])
                                {
                                    if (tileType[i][j] == BATTERY)
                                        poweredBatteries++;
                                    else if (tileType[i][j] != SOURCE)
                                        poweredTiles++;
                                }
                            }
                        }
                        // Even if one battery is powered
                        if (poweredBatteries > 0)
                            circuit = true;
                        
                    }

                    // level loop
                    bool win = false;
                    bool isQuit = false;
                    while (movesLeft > 0 && !win && !isQuit)
                    {
                        cout << endl;
                        cout << endl;
                        cout << "================================================================================" << endl;
                        cout << "LEVEL " << levelChoice << ": " << LEVEL_NAME[lvl]
                            << GRAY << "        Player: " << name << RESET << endl;
                        cout << GRAY << "Moves left: " << RESET << movesLeft << "/" << maxMoves
                            << GRAY << "    Score: " << YELLOW << score << " / " << targetScore << RESET
                            << "    Hints: " << hintsLeft << endl;
                        cout << "================================================================================" << endl;

                        cout << "    ";
                        for (int j = 0; j < COLS; j++) {
                            cout << "  " << BLUE << j << RESET << "   ";
                        }
                        cout << endl;

                        for (int i = 0; i < ROWS; i++) {
                            char topLine[COLS * 6 + 1];
                            char midLine[COLS * 6 + 1];
                            char botLine[COLS * 6 + 1];
                            int pos = 0;

                            // Each cell consist of three lines topLine, midLine and bottomLine
                            // Find out the direction of tile using BASE_OPEN
                            for (int j = 0; j < COLS; j++) {
                                int type = tileType[i][j];
                                int rot = tileRot[i][j];

                                bool openUp = BASE_OPEN[type][(UP - rot + 4) % 4];
                                bool openRight = BASE_OPEN[type][(RIGHT - rot + 4) % 4];
                                bool openDown = BASE_OPEN[type][(DOWN - rot + 4) % 4];
                                bool openLeft = BASE_OPEN[type][(LEFT - rot + 4) % 4];

                                char topArm;
                                if (openUp) {
                                    topArm = '|';
                                }
                                else {
                                    topArm = ' ';
                                }

                                char botArm;
                                if (openDown) {
                                    botArm = '|';
                                }
                                else {
                                    botArm = ' ';
                                }

                                char center;
                                if (type == SOURCE) {
                                    center = 'S';
                                }
                                else if (type == BATTERY) {
                                    center = 'B';
                                }
                                else if (powered[i][j]) {
                                    center = '*';
                                }
                                else if (type == STRAIGHT) {
                                    if (rot % 2 == 0) {
                                        center = '|';
                                    }
                                    else {
                                        center = '-';
                                    }
                                }
                                else {
                                    center = '+';
                                }

                                // Top row
                                topLine[pos] = ' ';
                                topLine[pos + 1] = ' ';
                                topLine[pos + 2] = topArm;
                                topLine[pos + 3] = ' ';
                                topLine[pos + 4] = ' ';
                                topLine[pos + 5] = ' ';

                                // Middle row:
                                if (openLeft) {
                                    midLine[pos] = '-';
                                    midLine[pos + 1] = '-';
                                }
                                else {
                                    midLine[pos] = ' ';
                                    midLine[pos + 1] = ' ';
                                }
                                midLine[pos + 2] = center;
                                if (openRight) {
                                    midLine[pos + 3] = '-';
                                    midLine[pos + 4] = '-';
                                }
                                else {
                                    midLine[pos + 3] = ' ';
                                    midLine[pos + 4] = ' ';
                                }
                                midLine[pos + 5] = ' ';

                                // Bottom row: "  |   "
                                botLine[pos] = ' ';
                                botLine[pos + 1] = ' ';
                                botLine[pos + 2] = botArm;
                                botLine[pos + 3] = ' ';
                                botLine[pos + 4] = ' ';
                                botLine[pos + 5] = ' ';

                                pos += 6;
                            }

                            topLine[pos] = '\0';
                            midLine[pos] = '\0';
                            botLine[pos] = '\0';

                            pos = 0;

                            cout << "    " << topLine << endl;
                            cout << "  " << BLUE << i << RESET << " " << midLine << endl;
                            cout << "    " << botLine << endl;

                            cout << endl;
                        }
                        cout << "OK. Build a path from S to a battery B." << endl;
                        cout << endl;
                        cout << " Commands: R row col | S row col U/D/L/R | H = hint | HELP | Q = quit" << endl << ">";
                        char rawCommand[LINE_SIZE];
                        char command[LINE_SIZE];
                        if (!cin.getline(rawCommand, LINE_SIZE)) {
                            if (cin.eof()) {
                                return 0;
                            }
                            cin.clear();
                            cin.ignore(10000, '\n');
                            continue;
                        }
                        // Removing starting and trailing spaces
                        int rawCommandLen = (int)strlen(rawCommand);
                        int start = 0, end = rawCommandLen - 1;
                        while (start <= end && rawCommand[start] == ' ') {
                            start++;
                        }
                        while (end >= start && rawCommand[end] == ' ') {
                            end--;
                        }
                        int writeI = 0;
                        for (int i = start; i <= end; i++)
                        {
                            command[writeI] = rawCommand[i];
                            writeI++;
                        }
                        command[writeI] = '\0';
                        // if command is empty
                        if (command[0] == '\0')
                        {
                            cout << RED << " Type a command. HELP shows the list." << RESET << endl;
                            continue;
                        }
                        // converting command uppercase
                        for (int i = 0; command[i] != '\0'; i++)
                        {
                            if ('a' <= command[i] && command[i] <= 'z')
                                command[i] -= 32;
                        }
                        // Split command in to tokens
                        char tokens[MAX_TOKENS][TOKEN_SIZE];
                        int tlen = 0;
                        int tokenCount = 0;
                        for (int i = 0; i < strlen(command); i++)
                        {
                            if (command[i] == ' ')
                            {
                                if (tlen > 0)
                                {
                                    if (tokenCount < MAX_TOKENS)
                                    {
                                        tokens[tokenCount][tlen] = '\0';
                                        tokenCount++;
                                        tokenCount++;
                                        tlen = 0;
                                    }

                                }
                            }
                            else
                            {
                                if (tlen < TOKEN_SIZE - 1)
                                {
                                    tokens[tokenCount][tlen] = command[i];
                                    tlen++;
                                }
                            }
                        }
                        // for adding \0 at the end of last token
                        if (tokenCount < MAX_TOKENS && tlen > 0) {
                            tokens[tokenCount][tlen] = '\0';
                        }
                    }
                }
                    
            }
            break;
        }
        case 2:
            // Print how to play
            cout << "HOW TO PLAY\n";
            cout << "  The board is an 8 x 8 grid of wire tiles. Energy leaves the source S and\n";
            cout << "  flows along wires. Two tiles connect only when both have an arm on the shared side.\n";
            cout << "  Rotate or swap tiles to build a path from S to a battery B.\n\n";
            cout << "  When a battery is powered you complete a CIRCUIT:\n";
            cout << "    - every powered wire tile is removed and replaced by a new random tile;\n";
            cout << "    - points = tiles x 10 x stage multiplier + 100 for each powered battery;\n";
            cout << "    - if the new tiles form another circuit, it is a CASCADE: the next stage\n";
            cout << "      scores again with a bigger multiplier (x2, then x3 at most), up to 10 stages.\n\n";
            cout << "  Each rotate or swap uses one move. Hints and help are free.\n";
            cout << "  Reach the target score before your moves run out to win the level.\n";
            cout << "  Moves you have left give a bonus of 10 points each.\n\n";
            cout << "COMMANDS (capital or small letters both work)\n";
            cout << "  R row col        Rotate a tile a quarter turn clockwise.  Example: R 4 2\n";
            cout << "  S row col dir    Swap a tile with its neighbour U, D, L or R. Example: S 4 2 R\n";
            cout << "  H                Hint: suggests a good move (limited, does not use a move)\n";
            cout << "  HELP             Show this list\n";
            cout << "  Q                Quit the level (asks to confirm)\n\n";
            cout << "SYMBOLS\n";
            cout << "  S = source (energy starts here)   B = battery (connect it to score)\n";
            cout << "  | and - = straight wire   + = corner, T-junction or cross   * = powered wire\n";
            cout << "  Yellow = powered.  White = connected, no power.  Red arm = powered but leads nowhere.\n";
            cout << "  Two tiles connect only when BOTH have an arm on the side they share.\n";
            break;
        case 3:
            cout << endl << "HIGH SCORES" << endl;
            if (hsCount == 0) {
                cout << "No levels completed yet." << endl;
            }
            else {
                cout << left << setw(4) << "Rank"
                    << setw(NAME_SIZE) << "Name"
                    << right << setw(7) << "Score"
                    << setw(8) << "Level" << endl;
                for (int i = 0; i < hsCount; i++) {
                    cout << left << setw(4) << (i + 1)
                        << setw(NAME_SIZE) << hsName[i]
                        << right << setw(7) << hsScore[i]
                        << setw(8) << hsLevel[i] << endl;
                }
            }
            break;
        }
    }
    return 0;
}