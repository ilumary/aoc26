#include <expected>
#include <bitset>
#include <vector>
#include <print>
#include <bit>

#include "ChunkedReader.hpp"

constexpr std::size_t max_bs_len = 192;

inline std::vector<std::uint64_t> mask(std::span<unsigned char> p) {
    std::uint64_t blocks = (p.size() + 63) / 64;
    std::vector<std::uint64_t> v(blocks);

    for (std::size_t b = 0; b < v.size(); b++) {
        std::uint64_t mask = 0;
        for (std::size_t i = (b << 6); i < std::min(p.size(), (b+1)<<6); i++) {
            if (p[i] == '#') {
                mask |= (std::uint64_t{1} << (i & 63)); // x & (N-1) where N is power of two is fast modulo
            }
        }
        v.at(b) = mask;
    }


    return v;
}

inline std::vector<std::uint64_t> vand(const std::vector<std::uint64_t>& v1, const std::vector<std::uint64_t>& v2) {
    std::vector<std::uint64_t> res(v1.size());
    for (std::size_t i = 0; i < v1.size(); i++) {
        res[i] = v1[i] & v2[i];
    }
    return res;
}

inline std::uint64_t count_squares(std::vector<std::uint64_t>& bm, std::int64_t d) {
    std::uint64_t result = 0;
    for (std::size_t i = 0; i < bm.size() - d/64; i++) {
        while (bm[i] > 0) {
            auto ht_pos = std::countr_zero(bm[i]);

            std::uint64_t pos = (i<<6) + ht_pos;
            std::uint64_t target_pos = pos + d;
            std::uint64_t target_pos_bm = std::uint64_t{1} << target_pos%64;
            std::size_t target_bm = target_pos/64;

            if (target_bm >= bm.size()) break;

            //std::println("    ht_pos: {} pos: {} target_pos: {} adjusted_target_pos_bm: {:064b} target_bm: {}", ht_pos, pos, target_pos, target_pos_bm, target_bm);

            if ((target_pos_bm & bm[target_pos/64]) > 0) {
                result += 1;
            }

            //std::println("    bm before: {:064b}", bm[i]);
            bm[i] &= ~(std::uint64_t{1} << ht_pos);
            //std::println("    bm after:  {:064b}", bm[i]);
        }
    }
    return result;
}

inline std::uint64_t count_unaligned_squares(const std::vector<std::bitset<max_bs_len>>& rows, std::size_t l) {
    // we go through the lines as we read them in so if we find a hashtag in the current line its the lowest point
    // because the rectangle should be tilted and we're searching for a specifc possible length, we search through all
    // possible combinations of (a,b) so offset by a to the right and b up. we can then shift the other rows accordingly
    // and jsut AND them all together because every corner then lands in the same column. that way we can detect all
    // tilted rectangles for a given offset for the whole row with just three shifts and three ANDs.
    //
    // I guess grid aligned squares is then just the case where b = 0. but i like my version above so im gonna keep it.
    const std::size_t n = rows.size() - 1;
    std::uint64_t res = 0;
    for (std::size_t a = l-1, b = 1; a >= 1 && b <= l-1; a--, b++) {
        // row n - b: >>a
        // row n - a: <<b
        // row n - a - b: <<(a-b)
        // AND all rows
        auto right = rows[n - b] >> a;
        auto left = rows[n - a] << b;
        auto top = a >= b ? rows[n - a - b] >> (a - b) : rows[n - a - b] << (b - a);
        res += (rows[n] & right & left & top).count();
    }

    return res;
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

    std::vector<std::vector<uint64_t>> bm; // bitmaps
    std::vector<std::bitset<max_bs_len>> bs; // bitsets
    uint64_t aligned = 0, unaligned = 0;
    for (const auto& line : reader) {
        auto v = mask(line);
        /*std::print("line: {} bitmap: ", line);
        for (const auto& r : v) {
            std::print("{:064b}", r);
        }
        std::print("\n");*/
        bm.push_back(v);

        int64_t last = bm.size() - 1;
        for(int64_t i = bm.size() - 2; i >= 0; i--) {
            // AND bm[i] & bm[last]
            auto comb = vand(bm[i], bm[last]);
            // check for squares at distance last-i in the first line.size() bytes
            std::int64_t d = last - i;

            //std::println("searching: last ({}) i ({}) d ({})", last, i, d);

            aligned += count_squares(comb, d);
        }

        // convert to bitmaps to easy cross boundary AND-ing for non-aligned squares
        // we keep the vec of uints above because std::countr_zero is not supported on bitmap directly
        std::bitset<max_bs_len> l_bs { 0 };
        for (auto b = v.rbegin(); b != v.rend(); ++b) {
            l_bs <<= 64;
            l_bs |= std::bitset<max_bs_len>(*b);
        }
        bs.push_back(l_bs);

        for (std::size_t i = 2; i < bs.size(); i++) {
            unaligned += count_unaligned_squares(bs, i);
        }
    }

    std::println("found {} aligned squares", aligned);
    std::println("found {} unaligned squares", unaligned);

    return 0;
}
