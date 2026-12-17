# Cache and Optimization Analysis

Name:

## 1. Struct layout

Explain why `Tile` contains padding. Identify each padding region and explain why it exists.
```text
  0     1   2–25    26–49  50–51  52–55     56    57–59 
[type][pad][values][deltas][pad][checksum][dirty] [pad]

Every type has an alignment requirement. The compiler lays out the struct so that when the CPU accesses a field, the field starts at an address that is valid for its type. A short must start at an address divisible by 2, and an int at an address divisible by 4. When the next free byte doesn't fit the rule, the compiler skips bytes until it does. Tile has three padding regions:

Byte 1: type takes byte 0, so the next free byte is 1. values is an array of shorts and can't start at an odd address, so byte 1 is skipped and values starts at byte 2.
Bytes 50–51: deltas ends at byte 49. checksum is an int, and 50 isn't divisible by 4, so two bytes are skipped and checksum starts at byte 52.
Bytes 57–59: dirty is at byte 56, so the fields end after 57 bytes. The struct's size is rounded up to 60, a multiple of its largest alignment (4), so that every tile in an array is aligned. If tiles were 57 bytes, the second tile would start at byte 57 and its checksum would be at byte 109, which isn't divisible by 4.
```
## 2. Policy report

Run:

```bash
make policy-report
```

Paste the twelve result rows below.

```text
PASTE RESULTS HERE
replacement,write policy,store-miss policy,hits,misses,evictions,write backs,lower writes,total cost
FIFO,write-through,write-allocate,21348,540,532,0,8064,452088
FIFO,write-through,no-write-allocate,21240,648,532,0,8064,457488
FIFO,write-back,write-allocate,21348,540,532,540,540,75888
FIFO,write-back,no-write-allocate,21240,648,532,540,648,86688
LRU,write-through,write-allocate,21348,540,532,0,8064,452088
LRU,write-through,no-write-allocate,21240,648,532,0,8064,457488
LRU,write-back,write-allocate,21348,540,532,540,540,75888
LRU,write-back,no-write-allocate,21240,648,532,540,648,86688
Random,write-through,write-allocate,21284,604,596,0,8064,455288
Random,write-through,no-write-allocate,21132,756,588,0,8064,462888
Random,write-back,write-allocate,21284,604,596,593,593,81738
Random,write-back,no-write-allocate,21132,756,588,587,747,97038
```

## 3. Replacement policy

Which replacement policy did you choose in `choose_cache_configuration`? Use your measured hits, misses, and evictions to explain why it was appropriate for this workload. If two policies tied, explain why the access pattern made their decisions equivalent.
```
I chose FIFO. With write-back and write-allocate, it had 21,348 hits, 540 misses and 532 evictions. The grid occupies exactly 540 cache lines, so each line was loaded only once, which is the fewest misses possible starting from an empty cache. The working set at any moment is one tile, which covers one or two cache lines, so it fits easily in the 8 slots.

FIFO and LRU tied with identical results. My program goes through the grid once, in memory order, and never returns to a line after moving past it. The line that arrived first is therefore also the least recently used, so both policies evict the same line. Random was worse, with 604 misses, because it sometimes evicted a line that was still in use and had to be loaded again.
```

## 4. Write policy

Did write-through or write-back perform better? Explain the result using dirty bits, repeated writes, write backs, and lower-level writes.
```
Write-back performed much better, with a cost of 75,888 compared to 452,088 for write-through (both with FIFO and write-allocate). Each tile has 14 writes: 12 values, the checksum and the dirty field. Write-through sends every one of them to memory immediately, which gives 14 × 576 = 8,064 lower-level writes.

With write-back, the first write to a cache line sets its dirty bit, and repeated writes to that line only change the cached copy. The line is written to memory once, when it is evicted or flushed. That gave 540 write backs and 540 lower-level writes, one for each cache line: 532 during evictions and 8 in the final flush.
```

## 5. Store-miss policy

Did write-allocate or no-write-allocate perform better? Explain whether a line written on a miss was reused soon afterward.
```
Write-allocate performed better, with a cost of 75,888 compared to 86,688 for no-write-allocate (both with FIFO and write-back). Most writes are hits under either policy, because each value is read just before it is written. A write can only miss when checksum or dirty falls at the start of a new cache line.

A line written on a miss was reused soon afterward, because the next tile begins on that same line. Write-allocate loads the line once, and the following accesses hit. No-write-allocate sends the write to memory without loading the line, and then has to load it anyway for the next tile. This caused 108 extra misses (648 compared to 540) and 108 extra lower-level writes (648 compared to 540).
```

## 6. Program organization

Compare the supplied naive simulated workload with your optimized simulated workload. Explain how your order of accesses changed temporal and spatial locality.
```
The naive version makes three separate passes over the grid (update values, compute checksums, set dirty), and each pass goes down columns instead of across rows. My version makes one pass in row order and does all the work for a tile before moving to the next one.

This improved temporal locality because a tile's values, checksum and dirty field are all handled while its cache lines are still loaded. In the naive version, those lines have been evicted by the time the next pass returns to the tile. In its third pass, all 576 accesses were misses.

It improved spatial locality because tiles in the same row are next to each other in memory, so the next tile usually begins on the cache line where the current one ends. The naive version jumps a full row ahead each time and loses that benefit.

With the same cache settings (8 lines, LRU, write-back, write-allocate), misses dropped from 2,628 to 540 and total cost dropped from 257,400 to 75,888. Accesses also dropped from 28,800 to 21,888, because I add each updated value to the checksum from local variables instead of reading all 12 values again.
```

## 7. 2D traversal

Explain how the real C grid is laid out in memory. Compare the address jump made by moving to the next column with the address jump made by moving to the next row while keeping the same column.
```
C stores a 2D array in row-major order: all of row 0, then all of row 1, and so on, with no gaps between rows. Each tile is 60 bytes and each row has 64 tiles.

Moving to the next column, from [row][column] to [row][column + 1], moves 60 bytes, which is less than one 64-byte cache line. The next tile is directly after the current one and usually begins on a line that is already loaded.

Moving to the next row in the same column, from [row][column] to [row + 1][column], moves 64 × 60 = 3,840 bytes, or 60 cache lines. That always lands on a different line, so going down columns wastes the rest of each line that was loaded.
```

## 8. Loop unrolling

What loop-control work is performed once per four values in your unrolled checksum but once per value in a normal scalar loop?
```
A normal loop does three pieces of control work for every value: it increments the counter, compares it with 12, and branches back to the top. My unrolled loop does that once per four values, so it makes 3 trips instead of 12. The 12 additions are the same; only the loop overhead is reduced.
```

## 9. SIMD

How many `short` lanes are processed by your 128-bit SSE2 operation? Why do the final four lanes need separate scalar handling?
```
My SSE2 operation processes 8 short lanes at once, because the register is 128 bits wide and each short is 16 bits (128 / 16 = 8). A tile has 12 values, so 4 are left over. A second 8-lane operation starting at lane 8 would cover lanes 8 to 15, but the array ends at lane 11. It would read and write past the end of values and into deltas. The last four lanes are therefore added one at a time.
```

## 10. Final benchmark

Paste your result from:

```bash
make benchmark
```

```text
PASTE RESULT HERE
Naive median:     0.027038 seconds
Optimized median: 0.004294 seconds
Improvement:      84.1%
PASS: performance target reached
```

Explain which parts of the speedup come from better memory locality and which parts come from reducing instruction overhead or processing multiple values per instruction.
```
Most of the speedup comes from better memory locality. In a separate timing of all three versions, the naive version took about 29 ms, my locality-only version from Module 7 about 6 ms, and the final version about 4.5 ms. Reordering the loops and merging the three passes therefore gave roughly 90% of the time saved, because the program stopped reloading the same cache lines.

The rest came from reducing instruction work. SIMD adds 8 values with one instruction, and unrolling reduces loop overhead. Together they made the locality version about 30% faster.
```

## 11. Inlining tradeoff

Would inlining a tiny helper always improve the program? Explain the possible benefit and the possible instruction-cache/code-size cost discussed in lecture.
```
No. Inlining replaces a function call with a copy of the function's code. For a tiny helper called many times, this removes the function-call overhead (passing arguments, the call and the return) and can let the compiler optimize the combined code. However, the code is copied everywhere the function is used, so the program gets larger. If it grows too much, it may no longer fit well in the instruction cache, and the extra instruction misses can cost more than the calls did. Inlining works best for small functions that are called often.
```
