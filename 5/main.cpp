#include <expected>
#include <bitset>
#include <vector>
#include <string>
#include <print>

#include "ChunkedReader.hpp"

// very brittle length based parsing. works for now
constexpr std::uint64_t apply_op(std::uint64_t n, std::string op) {
    if (op.size() == 1) {
        return (n * 10) + static_cast<std::uint64_t>(op[0] - '0');
    } else if (op.size() == 2) {
        if (op[0] == '*') {
            return n * static_cast<std::uint64_t>(op[1] - '0');
        } else {
            return n / static_cast<std::uint64_t>(op[1] - '0');
        }
    } else if (op.size() == 3) {
        std::uint64_t oct = 0, s = 1;

        while (n > 0) {
            oct += (s * (n%8));
            s *= 10;
            n /= 8;
        }

        return oct;
    } else if (op.size() == 4) {
        if (op[0] == 'b') {
            return n / 10;
        } else {
            std::uint64_t re = 0, s = 1;

            if (n == 0 && (op[0] - '0') == 0) {
                return op[3] - '0';
            }

            while (n > 0) {
                if (n%10 == (op[0] - '0')) {
                    re += s * (op[3] - '0');
                } else {
                    re += (s * (n%10));
                }
                s *= 10;
                n /= 10;
            }
            return re;
        }
    }

    return 0;
}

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

    for (const auto& line : reader) {
        if (line[0] == '#') continue;

        std::println("{}", std::string_view(reinterpret_cast<char*>(line.data()), line.size()));

        // [9] [*9] [/2] [1->9] [oct] [bksp]
        // [6] [*8] [9] [oct] [bksp] [*9] [/3] [0->5] [1->9]

        std::vector<std::string> ops;
        for (std::size_t i = 0; i < line.size(); i++) {
            if (line[i] == ' ') continue;

            if (line[i] == '[') {
                auto start = i+1;
                i += 2;
                while (line[i] != ']') {
                    i++;
                }
                ops.push_back(std::string(&line[start], &line[i]));
            }
        }

        std::bitset<10000> s {0};
        s.set(0);

        // do breadth-first search, three or 9999 loops over every value in the set, apply every operation on every number, add the result
        for (std::size_t i = 0; i < 9999; i++) {
            //std::println("loop {}:", i);

            std::bitset<10000> p {0};
            p.set(0);

            for (std::size_t j = 0; j < 9999; j++) {
                if (s.test(j)) {
                    for (const auto& o : ops) {
                        auto a = apply_op(j, o);
                        //std::println("  n: {} op: {} res: {}", j, o, a);
                        p.set(a > 9999 ? j : a);
                    }
                }
            }

            auto s1 = s;
            s |= p;
            if (s == s1) { break; } // if nothing changed, we're done
        }

        std::uint64_t sum = 0;
        for (std::size_t i = 0; i < 10000; i++) {
            if (s.test(i)) { sum += i; }
        }
        std::println("sum {}", sum);
    }

    return 0;
}
