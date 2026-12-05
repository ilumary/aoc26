#include <expected>
#include <cassert>
#include <bitset>
#include <print>
#include <span>

#include "ChunkedReader.hpp"

inline std::bitset<32768> period(const std::bitset<32768>& known, const std::bitset<32768>& m_c, std::size_t l) {
    std::bitset<32768> others = known & ~m_c, bad = 0;
    for (std::size_t i = 1; i < l; i++) {
        if ((m_c & (others >> i)).any()) {
            bad.set(i);
        }
    }
    return bad;
}

inline std::size_t solve(const std::span<unsigned char>& line) {
    assert(line.size() <= 8);

    std::size_t result = 0;
    std::bitset<32768> m_r = 0, m_o = 0, m_y = 0, m_g = 0, m_b = 0, m_v = 0;

    for (std::size_t i = 0; i < line.size(); i++) {
        switch (line[i]) {
            case 'r': m_r.set(i); break;
            case 'o': m_o.set(i); break;
            case 'y': m_y.set(i); break;
            case 'g': m_g.set(i); break;
            case 'b': m_b.set(i); break;
            case 'v': m_v.set(i); break;
        }
    }

    std::bitset<32768> known = m_r | m_o | m_y | m_g | m_b | m_v;
    std::bitset<32768> bad = 0;

    bad |= period(known, m_r, line.size());
    bad |= period(known, m_o, line.size());
    bad |= period(known, m_y, line.size());
    bad |= period(known, m_g, line.size());
    bad |= period(known, m_b, line.size());
    bad |= period(known, m_v, line.size());

    //std::println("bad: {:08b}", bad);

    // bad now contains conflict distances. if any unset conflict distance can divide a conflict distance it cannot be a period.
    // we can also rule out the first bit, it will never be set as a distance of 0 is impossible
    for (std::size_t i = 1; i <= line.size(); i++) {
        if (!bad.test(i)) {
            bool divides = false;
            for (std::size_t k = 1; k*i <= line.size(); k++) {
                if (bad.test(k*i)) {
                    divides = true;
                    break;
                }
            }

            if (!divides) {
                result = i;
                break;
            }
        }
    }

    //std::println("period: {}", result);

    return result;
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

    std::size_t result = 0;
    for (const auto& line : reader) {
        //std::println("{}", std::string_view(reinterpret_cast<char*>(line.data()), line.size()));

        // longest possible input is 8 so we'll use that. theoretically longer inputs are possible by increasing bitmap width
        result += solve(line);
    }

    std::println("result: {}", result);

    return 0;
}
