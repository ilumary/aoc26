#include <expected>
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

    std::array<uint64_t, 26> map{};
    map['r' - 'a'] = 1;
    map['o' - 'a'] = 2;
    map['y' - 'a'] = 3;
    map['g' - 'a'] = 4;
    map['b' - 'a'] = 5;
    map['v' - 'a'] = 6;

    for (const auto& line : reader) {
        if (line[0] == '#') continue;

        std::array<uint64_t, 6> counts{};
        uint64_t pos = 1, steps = 0;
        for (const unsigned char& ch : line) {
            auto target = map[ch - 'a'];
            //std::println("ch: {} pos: {} steps: {} target: {}", static_cast<char>(ch), pos, steps, target);
            if (target <= pos) {
                steps += (6 - pos) + target;
            } else {
                steps += (target - pos);
            }
            pos = target;
            counts[target-1] += 1;
        }

        //std::println("L: {}", line);

        std::println("challenge 1: {}", steps);

        //std::println("counts: {}", counts);

        uint64_t result = 0;
        std::array<uint64_t, 6> order {1, 6, 5, 4, 3, 2};

        pos = 1;
        for (std::size_t i = 0; i < order.size(); i++) {
            uint64_t color_jump = 0;
            if (counts[order[i]-1] > 0) {
                if (order[i] <= pos) {
                    color_jump += (6 - pos) + order[i];
                } else {
                    color_jump += (order[i] - pos);
                }
            }

            result += color_jump;

            if (counts[order[i]-1] > 0) {
                result += (6 * (counts[order[i]-1] - 1));
                pos = order[i];
            }

            //std::println("ch: {} pos:{} counts: {} color_jump: {} result: {}", order[i], pos, counts[order[i]-1], color_jump, result);
        }

        std::println("challenge 2: {}", result);
    }

    return 0;
}
