#include "cache_project.h"

int tile_size_bytes(void) {
    /* TODO */
    return 60;
}

int tile_type_offset(void) {
    /* TODO */
    return 0;
}

int tile_values_offset(void) {
    /* TODO */
    return 2;
}

int tile_deltas_offset(void) {
    /* TODO */
    return 26;
}

int tile_checksum_offset(void) {
    /* TODO */
    return 52;
}

int tile_dirty_offset(void) {
    /* TODO */
    return 56;
}

long tile_byte_offset(int row, int column, int columns) {
    /* TODO */
    long tile_count = (long)row * columns + column;
    return tile_count * tile_size_bytes();
}

long value_byte_offset(int row, int column, int lane, int columns) {
    /* TODO */
    long tile_count = (long)row * columns + column;
    return tile_count * tile_size_bytes() + tile_values_offset() + lane * (long)sizeof(short);
}

long delta_byte_offset(int row, int column, int lane, int columns) {
    /* TODO */
    long tile_count = (long)row * columns + column;
    return tile_count * tile_size_bytes() + tile_deltas_offset() + lane * (long)sizeof(short);
}

long checksum_byte_offset(int row, int column, int columns) {
    /* TODO */
    long tile_count = (long)row * columns + column;
    return tile_count * tile_size_bytes() + tile_checksum_offset();
}

long dirty_byte_offset(int row, int column, int columns) {
    /* TODO */
    long tile_count = (long)row * columns + column;
    return tile_count * tile_size_bytes() + tile_dirty_offset();
}
