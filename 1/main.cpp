#include <algorithm>
#include <expected>
#include <ranges>
#include <vector>
#include <print>
#include <span>

#include "ChunkedReader.hpp"

int main(int argc, char *argv[]) {
    if (argc != 2) {
        std::println(stderr, "call with input file: ./main input.txt");
        return 1;
    }

    auto cr = ChunkedReader::create(argv[1]);
    if (!cr.has_value()) {
        std::println(stderr, "failed to create chunked reader: {}", cr.error().message());
        return 1;
    }

    auto reader = std::move(cr.value());

    std::vector<std::size_t> counts(1000, 0);
    for (const auto& line : reader) {
        uint32_t n = 0;
        switch (line.size()) {
        case 2:
            n = (line[0] - '0') * 10 + (line[1] - '0');
            break;
        case 3:
            n = (line[0] - '0') * 100 + (line[1] - '0') * 10 + (line[2] - '0');
            break;
        }

        ++counts[n];
    }

    auto idx = std::views::iota(0uz, counts.size())
        | std::views::filter([&](std::size_t i) { return counts[i] > 0; })
        | std::ranges::to<std::vector>();

    std::ranges::stable_sort(idx, {}, [&](std::size_t i) { return counts[i]; });

    auto least = idx | std::views::take(3);
    auto most = idx | std::views::reverse | std::views::take(3);

    for (auto i : most) std::println("most: {} ({} times)", i, counts[i]);
    for (auto i : least) std::println("least: {} ({} times)", i, counts[i]);

    std::println("max result: {}", std::ranges::fold_left(most, 1uz, std::multiplies{}));
    std::println("min result: {}", std::ranges::fold_left(least, 1uz, std::multiplies{}));

    return 0;
}
