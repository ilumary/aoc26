#include <unordered_map>
#include <algorithm>
#include <expected>
#include <chrono>
#include <string>
#include <print>

#include "ChunkedReader.hpp"

typedef std::chrono::duration<unsigned long long, std::milli> milliseconds;
typedef std::chrono::duration<double, typename std::chrono::steady_clock::period> cycle;

constexpr std::string solve_first(std::string_view seed, std::uint64_t start, std::uint64_t length) {
    std::string pw(seed);
    std::uint32_t st = 0;

    while (pw.size() < start + length) {
        st += 1;

        std::string v(pw.data() + st - 1, st);
        std::reverse(v.begin(), v.end());

        pw.append(v);
    }

    return pw.substr(start-1, length);
}

constexpr std::string solve_second(std::string_view seed, std::uint64_t start, std::uint64_t length) {
    std::unordered_map<std::uint64_t, std::pair<std::uint64_t, std::uint64_t>> ca{}; // cache, pos -> (step, length)
    std::string res_pw = "";
    for (std::uint64_t pc = start; pc < start + length; pc++) {

        std::uint64_t crnt_pos = pc;
        while (crnt_pos > seed.size()) {
            std::uint64_t st = 0, crnt_length = seed.size();
            if (auto it = ca.find(crnt_pos); it != ca.end()) {
                st = it->second.first;
                crnt_length = it->second.second;
            } else {
                /*for (; crnt_length < crnt_pos; st++, crnt_length += st) {
                    //std::println("step {}: len: {}", st, crnt_length);
                }*/

                std::uint64_t k = crnt_pos - seed.size();
                st = static_cast<std::uint64_t>((std::sqrt(8.0L * k + 1) - 1) / 2);
                while (st * (st + 1) / 2 < k) ++st;
                while (st > 0 && (st - 1) * st / 2 >= k) --st;
                crnt_length = seed.size() + st * (st + 1) / 2;
            }

            if (crnt_pos < crnt_length) {
                ca.insert({crnt_pos+1, {st, crnt_length}});
            } else if (crnt_pos > crnt_length - st) {
                ca.insert({crnt_pos-1, {st, crnt_length}});
            }

            //std::println("  final length: {}", crnt_length);
            //std::println("  pw character at off {} is part of step {}", crnt_pos, st);

            // calculate position before current
            auto rel_pos = crnt_pos - (crnt_length - st);
            crnt_pos = (st - rel_pos) + st;
            //std::println("  rel_pos: {} prev pos: {}", rel_pos, crnt_pos);
        }

        //std::println("final index: {}", crnt_pos);
        res_pw += seed[crnt_pos-1];
        //std::println("appended {} to pw {}", seed[crnt_pos-1], res_pw);
    }

    return res_pw;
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

        std::string_view seed;
        std::uint64_t i = 0, start = 0, length = 0;

        while (line[i] != ' ') { i++; }

        seed = std::string_view(reinterpret_cast<char*>(line.data()), i);
        i++;

        while (line[i] != ' ') {
            start *= 10; start += (line[i] - '0'); i++;
        }

        i++;

        while (i < line.size()) {
            length *= 10; length += (line[i] - '0'); i++;
        }

        /*auto t0 = std::chrono::high_resolution_clock::now();
        std::string res1 = solve_first(seed, start, length);
        auto t1 = std::chrono::high_resolution_clock::now();
        std::println("password (appr. 1): {} (elapsed: {})",
                     res1, std::chrono::duration<double, std::milli>(t1 - t0));*/

        auto t2 = std::chrono::high_resolution_clock::now();
        std::string res2 = solve_second(seed, start + 100000000000000, length);
        auto t3 = std::chrono::high_resolution_clock::now();
        std::println("password (appr. 2): {} (elapsed: {})",
                     res2, std::chrono::duration<double, std::milli>(t3 - t2));
    }

    return 0;
}
