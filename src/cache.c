#include "cache_project.h"

void cache_init(Cache *cache,
                int capacity,
                int replacement_policy,
                int write_policy,
                int allocation_policy) {
    /* TODO */
    cache->capacity = capacity;
    cache->replacement_policy = replacement_policy;
    cache->write_policy = write_policy;
    cache->allocation_policy = allocation_policy;

    for (int i = 0; i < MAX_CACHE_LINES; i++) {
        cache->lines[i].valid = 0;
        cache->lines[i].line_number = 0;
        cache->lines[i].dirty = 0;
        cache->lines[i].inserted_at = 0;
        cache->lines[i].last_used_at = 0;
    }

    cache->clock = 0;
    cache->hits = 0;
    cache->misses = 0;
    cache->evictions = 0;
    cache->write_backs = 0;
    cache->lower_level_writes = 0;
    cache->random_state = 1;
}

int cache_find_line(const Cache *cache, int line_number) {
    /* TODO */
    for (int i = 0; i < cache->capacity; i++) {
        if (cache->lines[i].valid == 1 && cache->lines[i].line_number == line_number) {
            return i;
        }
    }

    return -1;
}

int choose_fifo(const Cache *cache) {
    /* TODO */
    int best = 0;
    for (int i = 0; i < cache->capacity; i++) {
        if (cache->lines[i].inserted_at < cache->lines[best].inserted_at) {
            best = i;
        }
    }
    return best;
}

int choose_lru(const Cache *cache) {
    /* TODO */
    int best = 0;
    for (int i = 0; i < cache->capacity; i++) {
        if (cache->lines[i].last_used_at < cache->lines[best].last_used_at) {
            best = i;
        }
    }
    return best;
}

int choose_random(Cache *cache) {
    /* TODO */
    return supplied_random_slot(cache);
}

void cache_access(Cache *cache, int byte_address, int is_write) {
    /* TODO */
    int line_number = byte_address / CACHE_LINE_BYTES;
    int slot = cache_find_line(cache, line_number);

    if (slot >= 0) {
        cache->hits++;
        cache->lines[slot].last_used_at = cache->clock;
    } else {
        cache->misses++;
        if (is_write && cache->allocation_policy == NO_WRITE_ALLOCATE) {
            cache->lower_level_writes++;
            cache->clock++;
            return;
        }

        for (int i = 0; i < cache->capacity; i++) {
            if (cache->lines[i].valid == 0) {
                slot = i;
                break;
            }
        }

        if (slot == -1) {
            if (cache->replacement_policy == REPLACEMENT_FIFO) {
                slot = choose_fifo(cache);
            } else if (cache->replacement_policy == REPLACEMENT_LRU) {
                slot = choose_lru(cache);
            } else {
                slot = choose_random(cache);
            }
            cache->evictions++;

            if (cache->lines[slot].dirty == 1) {
                cache->write_backs++;
                cache->lower_level_writes++;
            }
        }

        cache->lines[slot].dirty = 0;
        cache->lines[slot].inserted_at = cache->clock;
        cache->lines[slot].last_used_at = cache->clock;
        cache->lines[slot].line_number = line_number;
        cache->lines[slot].valid = 1;
    }
    if (is_write) {
        if (cache->write_policy == WRITE_THROUGH) {
            cache->lower_level_writes++;
        } else {
            cache->lines[slot].dirty = 1;
        }
    }
    cache->clock++;

}

void cache_flush(Cache *cache) {
    /* TODO */
    for (int i = 0; i < cache->capacity; i++) {
        if (cache->lines[i].valid == 1 && cache->lines[i].dirty == 1) {
            cache->write_backs++;
            cache->lower_level_writes++;
            cache->lines[i].dirty = 0;
        }
    }
}
