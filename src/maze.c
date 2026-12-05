#include <stdio.h>
#include <stdlib.h>
#include "maze.h"

int width;
unsigned char* wall_right;   // wall on the right of each cell
unsigned char* wall_down;    // wall below each cell
unsigned char* visited;

uint64_t next_rand(uint64_t* state) {   // xorshift64; the state must never be 0
    uint64_t x = *state;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    *state = x;
    return x;
}

/* Rows [row_start, row_end) of one strip when height rows are divided into
   strips parts. The first height % strips strips get one extra row. */
void strip_rows(int strip, int strips, int height, int* row_start, int* row_end) {
    int rows_each = height / strips, leftover = height % strips;
    *row_start = strip * rows_each + (strip < leftover ? strip : leftover);
    *row_end = *row_start + rows_each + (strip < leftover ? 1 : 0);
}

static void open_wall(int cell, int neighbour) {   // removes the wall between two neighbours
    if (cell / width == neighbour / width) {       // same row -> a right wall
        if (neighbour > cell) wall_right[cell] = 0;
        else                  wall_right[neighbour] = 0;
    }
    else {                                         // stacked rows -> a bottom wall
        if (neighbour > cell) wall_down[cell] = 0;
        else                  wall_down[neighbour] = 0;
    }
}

/* Randomised depth-first search over the rows [row_start, row_end). The
   search uses an explicit stack, so a strip with millions of cells cannot
   overflow the call stack, and it never leaves its strip, which keeps the
   threads or ranks independent of each other. */
void carve(int row_start, int row_end, uint64_t seed) {
    int strip_cells = (row_end - row_start) * width;
    int* stack = malloc(strip_cells * sizeof(int));
    int stack_top = 0;

    int start_cell = row_start * width;
    visited[start_cell] = 1;
    stack[stack_top++] = start_cell;

    while (stack_top > 0) {
        int current = stack[stack_top - 1];
        int row = current / width, col = current % width;

        int neighbours[4], count = 0;   // unvisited cells next to current, inside the strip
        if (row > row_start && !visited[current - width]) {
            neighbours[count++] = current - width;
        }
        if (row < row_end - 1 && !visited[current + width]) {
            neighbours[count++] = current + width;
        }
        if (col > 0 && !visited[current - 1]) {
            neighbours[count++] = current - 1;
        }
        if (col < width - 1 && !visited[current + 1]) {
            neighbours[count++] = current + 1;
        }

        if (count == 0) {
            stack_top--;                // dead end: backtrack
            continue;
        }

        int chosen = neighbours[next_rand(&seed) % count];   // pick a random direction
        open_wall(current, chosen);
        visited[chosen] = 1;
        stack[stack_top++] = chosen;
    }
    free(stack);
}

void print_maze(int height) {   // ASCII drawing of the whole maze on stdout
    for (int col = 0; col < width; col++) fputs("+--", stdout);
    fputs("+\n", stdout);
    for (int row = 0; row < height; row++) {
        putchar('|');
        for (int col = 0; col < width; col++) {
            fputs("  ", stdout);
            putchar(wall_right[row * width + col] ? '|' : ' ');
        }
        putchar('\n');
        for (int col = 0; col < width; col++) {
            putchar('+');
            fputs(wall_down[row * width + col] ? "--" : "  ", stdout);
        }
        fputs("+\n", stdout);
    }
}
