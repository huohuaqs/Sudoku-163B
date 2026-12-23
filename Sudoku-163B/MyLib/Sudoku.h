#pragma once

#include <stdbool.h>
#include <stdint.h>

// Empty cells are zero. Low 9 bits: current digit and untried candidates.
// High 7 bits: 0 = not stacked, 1..81 = previous index + 1, 82 = stack bottom.
enum { SUDOKU_ALL = 0x1FF, SUDOKU_END = 81 };

static inline uint16_t sudoku_value(uint16_t cell)
{
    // The lowest candidate is the current digit. Higher ones are untried.
    return (uint16_t)(cell & -cell);
}

static inline uint16_t sudoku_candidates(uint16_t grid[9][9], int pos)
{
    int row = pos / 9, col = pos % 9;
    int box_row = row / 3 * 3, box_col = col / 3 * 3;
    uint16_t used = 0;
    for (int k = 0; k < 9; ++k) {
        used |= sudoku_value(grid[row][k]);
        used |= sudoku_value(grid[k][col]);
        used |= sudoku_value(grid[box_row + k / 3][box_col + k % 3]);
    }
    return SUDOKU_ALL & ~used;
}

static inline void sudoku_push(uint16_t grid[9][9], uint8_t *top, int pos, uint16_t options)
{
    grid[pos / 9][pos % 9] = (uint16_t)(((*top + 1) << 9) | options);
    *top = (uint8_t)pos;
}

static inline bool sudoku_backtrack(uint16_t grid[9][9], uint8_t *top)
{
    while (*top != SUDOKU_END) {
        int pos = *top;
        uint16_t *cell = &grid[pos / 9][pos % 9];
        // Later assignments have all been undone. Clear the tried digit
        // without touching the link, and keep this frame if another remains.
        *cell &= *cell - 1;
        if (*cell & SUDOKU_ALL) return true;

        *top = (uint8_t)((*cell >> 9) - 1);
        *cell = 0;
    }
    return false;
}

static inline bool sudoku_prepare(uint16_t grid[9][9])
{
    for (int i = 0; i < 81; ++i) {
        uint16_t *cell = &grid[i / 9][i % 9];
        if (*cell > 9) return false;
        if (*cell) *cell = (uint16_t)(1u << (*cell - 1));
    }

    // Check clues before starting DFS. They never enter the stack.
    for (int i = 0; i < 81; ++i) {
        uint16_t *cell = &grid[i / 9][i % 9];
        if (!*cell) continue;
        uint16_t clue = *cell;
        *cell = 0;
        uint16_t allowed = sudoku_candidates(grid, i);
        *cell = clue;
        if (!(allowed & clue)) return false;
    }
    return true;
}

// Solve in place. Input uses 0 for blanks. On success the grid contains digits.
// On failure the working grid is discarded by the caller.
static inline bool solve_sudoku(uint16_t grid[9][9])
{
    if (!sudoku_prepare(grid)) return false;

    uint8_t top = SUDOKU_END;
    for (;;) {
        bool changed = false;
        int best = SUDOKU_END, fewest = 10;
        uint16_t best_options = 0;
        for (int pos = 0; pos < 81; ++pos) {
            if (grid[pos / 9][pos % 9]) continue;

            uint16_t options = sudoku_candidates(grid, pos);
            if (!options) {
                if (!sudoku_backtrack(grid, &top)) return false;
                changed = true;
                break;
            }
            if ((options & (options - 1)) == 0) {
                // Forced assignments must be undone with the branch that caused them.
                sudoku_push(grid, &top, pos, options);
                changed = true;
                continue;
            }

            // Only a stable scan can select a branch. Two is the minimum.
            if (changed || fewest == 2) continue;
            int count = 0;
            for (uint16_t bits = options; bits; bits &= bits - 1) ++count;
            if (count < fewest) {
                fewest = count;
                best = pos;
                best_options = options;
            }
        }
        if (changed) continue;
        if (best == SUDOKU_END) break;
        sudoku_push(grid, &top, best, best_options);
    }

    for (int i = 0; i < 81; ++i) {
        uint16_t *cell = &grid[i / 9][i % 9];
        uint16_t bit = sudoku_value(*cell);
        uint16_t digit = 1;
        while (bit >>= 1) ++digit;
        *cell = digit;
    }
    return true;
}
