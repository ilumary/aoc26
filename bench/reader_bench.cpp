#include <fstream>
#include <chrono>
#include <print>
#include <span>

#include "ChunkedReader.hpp"

typedef std::chrono::duration<unsigned long long, std::nano> nanoseconds;
typedef std::chrono::duration<double, typename std::chrono::steady_clock::period> cycle;

void bench_chunked_reader(std::string file) {
    std::println("ChunkedReader:");
    auto cr = ChunkedReader::create(file);
    if (!cr.has_value()) {
        std::println(stderr, "failed to create chunked reader: {}", cr.error().message());
        return;
    }

    auto reader = std::move(cr.value());

    uint64_t sum = 0, lines = 0;
    auto t0 = std::chrono::high_resolution_clock::now();
    for (const auto& line : reader) {
        sum += (line[0] - '0') * 10;
        sum += (line[1] - '0');
        ++lines;
    }
    auto t1 = std::chrono::high_resolution_clock::now();

    // input.txt: expected sum 17531612923
    std::println("sum: {} (expected {})", sum, 17531612923);

    auto ns_per_iter = cycle(t1-t0)/lines;

    std::println("elapsed time: {}", std::chrono::duration<double, std::milli>(t1 - t0));
    std::println("clock ticks per line: {} ns", ns_per_iter.count());
}

void bench_getline(std::string file) {
    std::println("std::getline():");
    std::ifstream in(file);
    if (!in) {
        std::println(stderr, "failed to open {}", file);
        return;
    }

    std::string line;
    std::uint64_t sum = 0, lines = 0;

    auto t0 = std::chrono::steady_clock::now();
    while (std::getline(in, line)) {
        sum += (line[0] - '0') * 10;
        sum += (line[1] - '0');
        ++lines;
    }
    auto t1 = std::chrono::steady_clock::now();

    std::println("sum: {} (expected {})", sum, 17531612923);
    auto ns_per_iter = cycle(t1-t0)/lines;

    std::println("elapsed time: {}", std::chrono::duration<double, std::milli>(t1 - t0));
    std::println("clock ticks per line: {} ns", ns_per_iter.count());

}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        std::println(stderr, "call with input file: ./main input.txt");
        return 1;
    }

    bench_getline(argv[1]);
    bench_chunked_reader(argv[1]);

    return 0;
}
