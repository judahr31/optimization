#include "cache_project.h"

long process_grid_locality(Tile grid[][GRID_COLS], int rows) {
    /* TODO */
    long total = 0;
    for (int row = 0; row < rows; row++) {
        for (int column = 0; column < GRID_COLS; column++) {
            Tile *tile = &grid[row][column];
            int sum = 0;

            for (int lane = 0; lane < TILE_LANES; lane++) {
                short value;
                short delta;

                value = tile->values[lane];
                delta = tile->deltas[lane];
                tile->values[lane] = (short)(value + delta);
                
                sum += value + delta;
            }

            tile->checksum = sum;
            total += sum;
            tile->dirty = 1;
        }
    }
    return total;
}

int sum_values_unrolled(const short values[TILE_LANES]) {
    int sum = 0;

    for (int i = 0; i < TILE_LANES; i += 4) {
        sum += values[i];
        sum += values[i + 1];
        sum += values[i + 2];
        sum += values[i + 3];
    }

    return sum;
}

void add_values_simd(short values[TILE_LANES],
                     const short deltas[TILE_LANES]) {
    /* TODO */
    __m128i value_reg = _mm_loadu_si128((const __m128i *)values);
    __m128i deltas_reg = _mm_loadu_si128((const __m128i *)deltas);
    __m128i result = _mm_add_epi16(value_reg, deltas_reg);
    _mm_storeu_si128((__m128i *)values, result);
    for (int lane = 8; lane < TILE_LANES; lane++) {
        values[lane] = values[lane] + deltas[lane];
    }
}

long process_grid_optimized(Tile grid[][GRID_COLS], int rows) {
    /* TODO */
    long total = 0;
    for (int row = 0; row < rows; row++) {
        for (int column = 0; column < GRID_COLS; column++) {
            Tile *tile = &grid[row][column];

            add_values_simd(tile->values, tile->deltas);
            int sum = sum_values_unrolled(tile->values);

            tile->checksum = sum;
            total += sum;
            tile->dirty = 1;
        }
    }
    return total;
}
