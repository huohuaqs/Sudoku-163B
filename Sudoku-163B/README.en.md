# Sudoku-163B

[简体中文](README.md) · **English**

A 9×9 Sudoku solver written in C. **The board doubles as the depth-first search (DFS) stack.** Each cell is a `uint16_t`. The low 9 bits hold the current digit and untried candidates. The high 7 bits link to the previous cell on the stack. A single byte tracks the top of the stack.

The solver uses no recursion or heap allocation. It scans rows, columns, and boxes on demand, saving the 54 bytes that a cache of 27 `uint16_t` masks would require.

## Build and run

Run the commands from the project root. In Visual Studio, you can also open [cmain.slnx](cmain/cmain.slnx), select `Release | x64`, and press Ctrl+F5. The project uses the v145 toolset.

**Windows · Developer PowerShell for Visual Studio**

```powershell
cl /nologo /O2 /std:c17 cmain.c /Fe:sudoku.exe
Get-Content examples/classic.txt | .\sudoku.exe
```

**Linux / macOS · GCC or Clang**

```sh
cc -O2 -std=c17 cmain.c -o sudoku
./sudoku < examples/classic.txt
```

The [command-line program](cmain.c) reads the first 81 digits, ignoring whitespace. Use `0` for an empty cell. The solver prints the first solution it finds and does not check for uniqueness.

Conflicting clues and unsolvable puzzles both produce `No solution`. If the program encounters an invalid character or reaches the end of input before reading 81 digits, it writes `Invalid input` to standard error. The exit code is 0 on success and 1 on failure.

### Example

The input from [classic.txt](examples/classic.txt) is on the left and the output is on the right.

```text
530070000      5 3 4 6 7 8 9 1 2
600195000      6 7 2 1 9 5 3 4 8
098000060      1 9 8 3 4 2 5 6 7
800060003      8 5 9 7 6 1 4 2 3
400803001      4 2 6 8 5 3 7 9 1
700020006      7 1 3 9 2 4 8 5 6
060000280      9 6 1 5 3 7 2 8 4
000419005      2 8 7 4 1 9 6 3 5
000080079      3 4 5 2 8 6 1 7 9
```

### Use the solver in another C project

Copy [MyLib/Sudoku.h](MyLib/Sudoku.h) into your project. Supply a `uint16_t grid[9][9]` with values from 0 through 9.

```c
#include "MyLib/Sudoku.h"

int main(void)
{
    uint16_t grid[9][9] = {0};  // Start with an empty board.
    return solve_sudoku(grid) ? 0 : 1;
}
```

On success, `solve_sudoku(grid)` returns `true` and replaces the input with the solved grid. If it returns `false`, the grid may already have changed. Make a copy before calling the solver if you need the original puzzle.

## How one cell holds both digits and a stack link

```text
bit    15               9   8                   0
       ┌─────────────────┬───────────────────────┐
       │  previous + 1   │   9 8 7 6 5 4 3 2 1   │
       └─────────────────┴───────────────────────┘
              7 bits              9 bits
```

Cells are numbered in row-major order using `9 * row + col`, with both coordinates starting at zero. Empty cells hold zero until the solver assigns a digit. Each scan computes their candidates on demand. A given clue has one digit bit set and never enters the stack.

| High 7 bits | Meaning |
|---|---|
| 0 | Off the stack, either an empty cell or a given clue |
| 1–81 | Previous cell index plus one, decoding to 0–80 |
| 82 | Bottom of the stack, decoding to the empty-stack marker 81 |

The separate `uint8_t top` holds an actual cell index from 0 to 80, or 81 for an empty stack. Even a puzzle that starts completely blank can hold all 81 stack entries inside the board.

### Why backtracking can reuse candidates

Suppose a cell allows 2, 5, and 8 when it enters the stack. The lowest set bit selects the current digit. The other set bits preserve choices for later.

| Low 9 bits | Current digit | Untried digits |
|---|---:|---|
| `010010010` | 2 | 5, 8 |
| `010010000` | 5 | 8 |
| `010000000` | 8 | None |
| `000000000` | Pop | Restore the empty cell |

`cell & -cell` isolates the bit for the current digit. During backtracking, `cell &= cell - 1` clears only the lowest set bit. Every cell on the stack has at least one digit bit set before this operation, so the link in the high 7 bits stays intact.

When the search returns to a cell, it has undone every later assignment and kept every earlier one. The constraints from its row, column, and box are therefore the same as when it entered the stack. The remaining choices are still valid. If the digit was forced, clearing it leaves no choices and the solver pops the cell immediately.

### When to branch

1. Scan empty cells and rule out digits already used in their row, column, or box. If only one candidate remains, assign it immediately and push the cell. This lets the solver undo deductions that depended on a guess.
2. If a cell has no candidates, backtrack. If the stack runs out of choices, the puzzle has no solution.
3. When a full scan makes no assignments, choose an empty cell with the fewest candidates and try them in ascending order. If no empty cells remain, return the solution.

Each branch discards only choices it has already tried, and a path contains at most 81 assignments. The search always terminates, though the amount of work varies widely across puzzles.

## Memory and performance

| Data | Size |
|---|---:|
| `uint16_t grid[9][9]` including DFS links | 162 B |
| `uint8_t top` | 1 B |
| **Board and stack index combined** | **163 B** |

The 163-byte figure covers the board and stack index. Temporary variables, function call frames, the C runtime, and I/O buffers are additional. Deeper searches require no extra call frames or copies of the board.

### Run the benchmark

[bench.c](bench.c) checks the expected outcome of each of the five example puzzles. For each solution it verifies every row, column, box, and original clue. Build it separately from `cmain.c` because each file defines its own `main`. Run it from the project root.

```powershell
cl /nologo /O2 /std:c17 bench.c /Fe:bench.exe
.\bench.exe
```

On Linux or macOS, run `cc -O2 -std=c17 bench.c -o bench && ./bench`.

The measurements below come from a Ryzen 7 9700X running the MSVC x64 build with `/O2`. Each round solves the same puzzle repeatedly. The table reports the median of 11 per-round averages. Timing includes copying the input board before each solve and excludes file I/O and solution validation. Results vary with hardware, compiler, and system load.

| Puzzle | What it exercises | Time per solve |
|---|---|---:|
| [Classic](examples/classic.txt) | Forced moves | 1.95 µs |
| [Empty board](examples/empty.txt) | All 81 stack entries, stopping at the first solution | 27.33 µs |
| [Unsolvable](examples/unsolvable.txt) | Exhausting the search despite no duplicate clues | 35.00 µs |
| [AI Escargot](examples/escargot.txt) | Propagation and backtracking | 19.50 µs |
| [Inkala](examples/inkala.txt) | Extensive branching and backtracking | 1.31 ms |

## Development note

OpenAI Codex assisted with development and documentation. The solver and benchmark both run offline.
