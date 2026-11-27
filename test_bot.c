#include <stdio.h>
#include <stdlib.h>
#include "game.h"
#include "bot.h"

#define GAMES 10

static int passed = 0;
static int failed = 0;

static void check(int condition, const char *name) {
    if (condition) {
        printf("PASS: %s\n", name);
        passed++;
    } else {
        printf("FAIL: %s\n", name);
        failed++;
    }
}

static int boxSides(const Board *b, int r, int c) {
    return b->hLines[r][c] + b->hLines[r + 1][c] +
           b->vLines[r][c] + b->vLines[r][c + 1];
}

static int countThreeSided(const Board *b) {
    int n = 0;
    for (int r = 0; r < BOX_ROWS; r++)
        for (int c = 0; c < BOX_COLS; c++)
            if (boxSides(b, r, c) == 3)
                n++;
    return n;
}

static int listMoves(const Board *b, int moves[][4]) {
    int n = 0;
    for (int r = 0; r < DOT_ROWS; r++)
        for (int c = 0; c < DOT_COLS - 1; c++)
            if (isValidMove(b, r, c, r, c + 1)) {
                moves[n][0] = r; moves[n][1] = c; moves[n][2] = r; moves[n][3] = c + 1; n++;
            }
    for (int r = 0; r < DOT_ROWS - 1; r++)
        for (int c = 0; c < DOT_COLS; c++)
            if (isValidMove(b, r, c, r + 1, c)) {
                moves[n][0] = r; moves[n][1] = c; moves[n][2] = r + 1; moves[n][3] = c; n++;
            }
    return n;
}

static void randomMove(const Board *b, int *r1, int *c1, int *r2, int *c2) {
    int moves[64][4];
    int n = listMoves(b, moves);
    int i = rand() % n;
    *r1 = moves[i][0]; *c1 = moves[i][1]; *r2 = moves[i][2]; *c2 = moves[i][3];
}

static void greedyMove(const Board *b, int *r1, int *c1, int *r2, int *c2) {
    int moves[64][4];
    int n = listMoves(b, moves);
    int safe[64];
    int safeCount = 0;

    for (int i = 0; i < n; i++) {
        Board sim = *b;
        int before = sim.scoreA + sim.scoreB;
        makeMove(&sim, moves[i][0], moves[i][1], moves[i][2], moves[i][3]);
        if (sim.scoreA + sim.scoreB > before) {
            *r1 = moves[i][0]; *c1 = moves[i][1]; *r2 = moves[i][2]; *c2 = moves[i][3];
            return;
        }
        if (countThreeSided(&sim) == countThreeSided(b))
            safe[safeCount++] = i;
    }

    int i = (safeCount > 0) ? safe[rand() % safeCount] : rand() % n;
    *r1 = moves[i][0]; *c1 = moves[i][1]; *r2 = moves[i][2]; *c2 = moves[i][3];
}

static void testEmptyBoard(void) {
    Board b;
    initBoard(&b);
    int r1, c1, r2, c2;
    botChooseMove(&b, &r1, &c1, &r2, &c2);
    check(isValidMove(&b, r1, c1, r2, c2), "empty board: bot move is valid");
}

static void testTakesFreeBox(void) {
    Board b;
    initBoard(&b);
    b.hLines[2][2] = LINE_DRAWN;
    b.hLines[3][2] = LINE_DRAWN;
    b.vLines[2][2] = LINE_DRAWN;
    int r1, c1, r2, c2;
    botChooseMove(&b, &r1, &c1, &r2, &c2);
    check(r1 == 2 && c1 == 3 && r2 == 3 && c2 == 3, "free box: bot draws the 4th side");
}

static void testAvoidsThirdSide(void) {
    int ok = 1;
    for (int t = 0; t < 50; t++) {
        Board b;
        initBoard(&b);
        b.hLines[0][0] = LINE_DRAWN;
        b.vLines[0][0] = LINE_DRAWN;
        b.hLines[2][3] = LINE_DRAWN;
        b.vLines[2][4] = LINE_DRAWN;
        int r1, c1, r2, c2;
        botChooseMove(&b, &r1, &c1, &r2, &c2);
        makeMove(&b, r1, c1, r2, c2);
        if (countThreeSided(&b) != 0)
            ok = 0;
    }
    check(ok, "safe move: bot never gives a 3rd side while safe moves exist");
}

static void testEndgame(void) {
    Board b;
    initBoard(&b);
    for (int r = 0; r < DOT_ROWS; r++)
        for (int c = 0; c < DOT_COLS - 1; c++)
            b.hLines[r][c] = LINE_DRAWN;
    for (int r = 0; r < DOT_ROWS - 1; r++) {
        b.vLines[r][0] = LINE_DRAWN;
        b.vLines[r][DOT_COLS - 1] = LINE_DRAWN;
    }
    b.vLines[0][1] = LINE_DRAWN;
    int r1, c1, r2, c2;
    botChooseMove(&b, &r1, &c1, &r2, &c2);
    check(isValidMove(&b, r1, c1, r2, c2), "endgame: bot move is valid");
}

static int playGame(int opponentIsGreedy, int *allValid) {
    Board b;
    initBoard(&b);
    while (!isGameOver(&b)) {
        int r1, c1, r2, c2;
        if (b.currentPlayer == PLAYER_B) {
            botChooseMove(&b, &r1, &c1, &r2, &c2);
            if (!isValidMove(&b, r1, c1, r2, c2)) {
                *allValid = 0;
                return 0;
            }
        } else if (opponentIsGreedy) {
            greedyMove(&b, &r1, &c1, &r2, &c2);
        } else {
            randomMove(&b, &r1, &c1, &r2, &c2);
        }
        makeMove(&b, r1, c1, r2, c2);
    }
    return b.scoreB > b.scoreA;
}

static void testAgainst(int greedy, const char *validName, const char *winName, int minWins) {
    int allValid = 1;
    int wins = 0;
    for (int g = 0; g < GAMES; g++)
        wins += playGame(greedy, &allValid);
    printf("      bot won %d of %d games\n", wins, GAMES);
    check(allValid, validName);
    check(wins >= minWins, winName);
}

int main(void) {
    srand(42);
    testEmptyBoard();
    testTakesFreeBox();
    testAvoidsThirdSide();
    testEndgame();
    testAgainst(0, "vs random: every bot move valid", "vs random: bot wins almost every game", GAMES - 1);
    testAgainst(1, "vs greedy: every bot move valid", "vs greedy: bot wins most games", GAMES * 2 / 3);
    printf("\n%d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}
