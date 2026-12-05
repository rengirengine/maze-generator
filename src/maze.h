#ifndef MAZE_H
#define MAZE_H
#include <stdint.h>

/* Grid state shared by both programs. Cell (row, col) has the index
   row * width + col, and a wall flag of 1 means that the wall is closed. */
extern int width;
extern unsigned char* wall_right;   // wall on the right of each cell
extern unsigned char* wall_down;    // wall below each cell
extern unsigned char* visited;

uint64_t next_rand(uint64_t* state);
void strip_rows(int strip, int strips, int height, int* row_start, int* row_end);
void carve(int row_start, int row_end, uint64_t seed);
void print_maze(int height);

#endif
