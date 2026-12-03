# Advent of Code 2026

Just doing it for fun. Problem statements or inputs are not included. Everything is c++ with a focus on performance. Maybe I'll add descriptions on harder or unclear solutions to puzzles. I will also be doing benchmarks on specific parts of my code.

## Fast Stuff

For each of the problems, I found myself writing the same boilerplate line parsing logic that just reads from a text file.
So I added a `util/` folder and implemented a ChunkedReader class. I started with `std::getline` but obviously thats rather
slow. It gave me a good baseline for benchmarking though. So I put in some work and now it is very optimized. It has custom
SIMD data paths for ARM NEON and AVX-2. I wrote a small benchmark for it (in `bench/`) and tested it on different files.
Below is the output for a file with very short lines:

```
std::getline():
sum: 17531612923 (expected 17531612923)
elapsed time: 11006.2ms
clock ticks per line: 30.751031852095416 ns

ChunkedReader:
sum: 17531612923 (expected 17531612923)
elapsed time: 661.815ms
clock ticks per line: 1.849090217472138 ns
```

And all I use it for is parsing a few KB of puzzle input. But I like it. Maybe I'll add it to my 1-Billion Rows Challenge.
