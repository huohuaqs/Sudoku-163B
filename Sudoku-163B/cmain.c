#include <stdio.h>
#include <stdint.h>
#include <ctype.h>
#include "MyLib/Sudoku.h"

int main(void) {
	uint16_t Sudoku[9][9];
	for (int i = 0; i < 81; i++) {
		int x;
		do {
			x = getchar();
		} while (isspace(x));
		if (x < '0' || x > '9') {
			fputs("Invalid input\n", stderr);
			return 1;
		}
		Sudoku[i / 9][i % 9] = (uint16_t)(x - '0');
	}

	if (!solve_sudoku(Sudoku)) {
		puts("No solution");
		return 1;
	}

	for (int row = 0; row < 9; ++row) {
		for (int col = 0; col < 9; ++col)
			printf("%d%c", Sudoku[row][col], col == 8 ? '\n' : ' ');
	}
	return 0;
}
