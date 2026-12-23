#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "MyLib/Sudoku.h"

typedef uint16_t Board[9][9];

static const struct {
    const char *path;
    bool solvable;
    int repeats;
} cases[] = {
    {"examples/classic.txt",    true,  20000},
    {"examples/empty.txt",      true,   1500},
    {"examples/unsolvable.txt", false,  1200},
    {"examples/escargot.txt",   true,   2000},
    {"examples/inkala.txt",     true,     32}
};

static bool read_board(const char *path, Board grid)
{
#ifdef _MSC_VER
    FILE *file = NULL;
    if (fopen_s(&file, path, "r")) return false;
#else
    FILE *file = fopen(path, "r");
    if (!file) return false;
#endif
    for (int i = 0; i < 81; ++i) {
        int ch;
        do { ch = fgetc(file); } while (isspace(ch));
        if (ch < '0' || ch > '9') {
            fclose(file);
            return false;
        }
        grid[i / 9][i % 9] = (uint16_t)(ch - '0');
    }
    fclose(file);
    return true;
}

static bool valid_solution(Board input, Board grid)
{
    for (int i = 0; i < 9; ++i) {
        for (int j = 0; j < 9; ++j) {
            if (grid[i][j] < 1 || grid[i][j] > 9) return false;
            if (input[i][j] && grid[i][j] != input[i][j]) return false;
        }
    }
    for (int i = 0; i < 9; ++i) {
        unsigned row = 0, col = 0, box = 0;
        for (int j = 0; j < 9; ++j) {
            row |= 1u << grid[i][j];
            col |= 1u << grid[j][i];
            box |= 1u << grid[i / 3 * 3 + j / 3][i % 3 * 3 + j % 3];
        }
        if (row != 0x3FE || col != 0x3FE || box != 0x3FE) return false;
    }
    return true;
}

static int compare(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

int main(void)
{
    // Keep the compiler from folding identical solves across iterations.
    bool (*volatile run)(Board) = solve_sudoku;
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        Board input, work;
        if (!read_board(cases[i].path, input)) {
            fprintf(stderr, "Cannot read %s\n", cases[i].path);
            return 1;
        }
        memcpy(work, input, sizeof work);
        bool solved = run(work);
        if (solved != cases[i].solvable || (solved && !valid_solution(input, work))) {
            fprintf(stderr, "Failed: %s\n", cases[i].path);
            return 1;
        }
        double times[11];
        for (int round = 0; round < 11; ++round) {
            clock_t start = clock();
            for (int n = 0; n < cases[i].repeats; ++n) {
                memcpy(work, input, sizeof work);
                if (run(work) != solved) return 1;
            }
            times[round] = 1e6 * (clock() - start) / CLOCKS_PER_SEC / cases[i].repeats;
        }
        qsort(times, 11, sizeof times[0], compare);
        printf("PASS  %-26s %10.2f us\n", cases[i].path, times[5]);
    }
    return 0;
}
