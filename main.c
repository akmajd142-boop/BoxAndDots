#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include "game.h"
#include "display.h"
#include "input.h"
#include "bot.h"

int selectGameMode(void) {
    int mode;
    char line[100];
    char extra;

    while (1) {
        printf("\n===== DOTS AND BOXES =====\n");
        printf("1. Player vs Player\n");
        printf("2. Player vs Bot\n");
        printf("Select game mode: ");
        fflush(stdout);
        if (!fgets(line, sizeof(line), stdin)) {
            return 0;
        }

        if (sscanf(line, "%d %c", &mode, &extra) == 1 &&
            (mode == 1 || mode == 2)) {
            return mode;
        }

        printf("Invalid choice. Enter 1 or 2.\n");
    }
}

int main(void) {
    srand(time(NULL));
    int mode = selectGameMode();

    if (mode == 0) {
        printf("Input ended. Exiting game.\n");
        return 1;
    }

    Board board;
    initBoard(&board);

    int r1, c1, r2, c2;
    printf("\n\n");
    printBoard(&board);
    printScores(&board);

    while (!isGameOver(&board)) {

        int isBotTurn =
            (mode == 2 && board.currentPlayer == PLAYER_B);

        if (isBotTurn) {
            printf("\nBot is thinking...\n");

            botChooseMove(&board, &r1, &c1, &r2, &c2);

            if (!isValidMove(&board, r1, c1, r2, c2)) {
                fprintf(stderr, "Error: Bot selected an invalid move.\n");
                return 1;
            }

            printf("Bot plays: (%d, %d) -> (%d, %d)\n",
                   r1, c1, r2, c2);

        } else {
            printf("Player %c's turn. Enter the row and "
                   "column of the first dot and second dot:\n",
                   board.currentPlayer);

            if (!readMove(&r1, &c1, &r2, &c2)) {
                printf("Input ended. Exiting game.\n");
                return 1;
            }

            if (!isValidMove(&board, r1, c1, r2, c2)) {
                printf("Invalid move. Try again.\n");
                continue;
            }
        }

        int claimed = makeMove(&board, r1, c1, r2, c2);

        if (claimed > 0) {
            printf("%d box(es) claimed!\n", claimed);
        }

        printBoard(&board);
        printScores(&board);
    }

    char winner = getWinner(&board);

    if (winner == 'T') {
        printf("Game over! It's a tie!\n");
    } else if (mode == 2 && winner == PLAYER_B) {
        printf("Game over! The bot wins!\n");
    } else {
        printf("Game over! Player %c wins!\n", winner);
    }

    return 0;
}
