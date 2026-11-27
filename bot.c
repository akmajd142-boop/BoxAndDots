#include <stdlib.h>
#include "bot.h"

#define MAX_LINES ((DOT_ROWS * (DOT_COLS - 1)) + ((DOT_ROWS - 1) * DOT_COLS))
#define UNKNOWN 127

typedef struct {
    int horizontal;
    int r;
    int c;
} Line;

static signed char *memo;
static Line endLines[ENDGAME_LIMIT];
static int endCount;

static int sides(const Board *b, int r, int c) {
    return b->hLines[r][c] + b->hLines[r + 1][c] +
           b->vLines[r][c] + b->vLines[r][c + 1];
}

static void setLine(Board *b, Line m, int value) {
    if (m.horizontal)
        b->hLines[m.r][m.c] = value;
    else
        b->vLines[m.r][m.c] = value;
}

static int neighbourBoxes(Line m, int boxR[2], int boxC[2]) {
    int n = 0;
    if (m.horizontal) {
        if (m.r > 0) { boxR[n] = m.r - 1; boxC[n] = m.c; n++; }
        if (m.r < BOX_ROWS) { boxR[n] = m.r; boxC[n] = m.c; n++; }
    } else {
        if (m.c > 0) { boxR[n] = m.r; boxC[n] = m.c - 1; n++; }
        if (m.c < BOX_COLS) { boxR[n] = m.r; boxC[n] = m.c; n++; }
    }
    return n;
}

static int countWithSides(const Board *b, Line m, int wanted) {
    int boxR[2], boxC[2];
    int n = neighbourBoxes(m, boxR, boxC);
    int count = 0;
    for (int i = 0; i < n; i++)
        if (sides(b, boxR[i], boxC[i]) == wanted)
            count++;
    return count;
}

static int boxesCompleted(Board *b, Line m) {
    setLine(b, m, LINE_DRAWN);
    int done = countWithSides(b, m, 4);
    setLine(b, m, LINE_EMPTY);
    return done;
}

static int isSafe(const Board *b, Line m) {
    return countWithSides(b, m, 2) == 0 && countWithSides(b, m, 3) == 0;
}

static int listEmptyLines(const Board *b, Line out[]) {
    int n = 0;
    for (int r = 0; r < DOT_ROWS; r++)
        for (int c = 0; c < DOT_COLS - 1; c++)
            if (b->hLines[r][c] == LINE_EMPTY) {
                out[n].horizontal = 1; out[n].r = r; out[n].c = c; n++;
            }
    for (int r = 0; r < DOT_ROWS - 1; r++)
        for (int c = 0; c < DOT_COLS; c++)
            if (b->vLines[r][c] == LINE_EMPTY) {
                out[n].horizontal = 0; out[n].r = r; out[n].c = c; n++;
            }
    return n;
}

static int boxesGivenAway(const Board *b, Line m) {
    Board sim = *b;
    Line lines[MAX_LINES];
    int given = 0;

    setLine(&sim, m, LINE_DRAWN);

    int found = 1;
    while (found) {
        found = 0;
        int n = listEmptyLines(&sim, lines);
        for (int i = 0; i < n; i++) {
            int got = boxesCompleted(&sim, lines[i]);
            if (got > 0) {
                setLine(&sim, lines[i], LINE_DRAWN);
                given += got;
                found = 1;
                break;
            }
        }
    }
    return given;
}

static int solve(Board *b, int mask) {
    int full = (1 << endCount) - 1;
    if (mask == full)
        return 0;
    if (memo[mask] != UNKNOWN)
        return memo[mask];

    int best = -TOTAL_BOXES - 1;
    for (int i = 0; i < endCount; i++) {
        if (mask & (1 << i))
            continue;
        int got = boxesCompleted(b, endLines[i]);
        setLine(b, endLines[i], LINE_DRAWN);
        int rest = solve(b, mask | (1 << i));
        setLine(b, endLines[i], LINE_EMPTY);
        int value = (got > 0) ? got + rest : -rest;
        if (value > best)
            best = value;
    }
    memo[mask] = (signed char)best;
    return best;
}

static Line endgameMove(const Board *b) {
    Board work = *b;
    memo = malloc((size_t)1 << endCount);
    for (int i = 0; i < (1 << endCount); i++)
        memo[i] = UNKNOWN;

    int bestIndex = 0;
    int best = -TOTAL_BOXES - 1;
    for (int i = 0; i < endCount; i++) {
        int got = boxesCompleted(&work, endLines[i]);
        setLine(&work, endLines[i], LINE_DRAWN);
        int rest = solve(&work, 1 << i);
        setLine(&work, endLines[i], LINE_EMPTY);
        int value = (got > 0) ? got + rest : -rest;
        if (value > best) {
            best = value;
            bestIndex = i;
        }
    }

    free(memo);
    memo = NULL;
    return endLines[bestIndex];
}

static Line heuristicMove(const Board *b, Line lines[], int n) {
    Board work = *b;

    for (int i = 0; i < n; i++)
        if (boxesCompleted(&work, lines[i]) > 0)
            return lines[i];

    Line safe[MAX_LINES];
    int safeCount = 0;
    for (int i = 0; i < n; i++)
        if (isSafe(b, lines[i]))
            safe[safeCount++] = lines[i];
    if (safeCount > 0)
        return safe[rand() % safeCount];

    int bestIndex = 0;
    int fewest = TOTAL_BOXES + 1;
    for (int i = 0; i < n; i++) {
        int given = boxesGivenAway(b, lines[i]);
        if (given < fewest) {
            fewest = given;
            bestIndex = i;
        }
    }
    return lines[bestIndex];
}

void botChooseMove(const Board *b, int *r1, int *c1, int *r2, int *c2) {
    Line lines[MAX_LINES];
    int n = listEmptyLines(b, lines);

    if (n == 0) {
        *r1 = *c1 = *r2 = *c2 = -1;
        return;
    }

    Line m;
    if (n <= ENDGAME_LIMIT) {
        endCount = n;
        for (int i = 0; i < n; i++)
            endLines[i] = lines[i];
        m = endgameMove(b);
    } else {
        m = heuristicMove(b, lines, n);
    }

    *r1 = m.r;
    *c1 = m.c;
    if (m.horizontal) {
        *r2 = m.r;
        *c2 = m.c + 1;
    } else {
        *r2 = m.r + 1;
        *c2 = m.c;
    }
}
