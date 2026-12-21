#include <expected>
#include <bitset>
#include <vector>
#include <string>
#include <queue>
#include <print>

#include "ChunkedReader.hpp"

// this could have been solved way less complicated by using seperate bools for counted and enqueued
struct trace {
    // counted, enqueued, L, J, F, 7, -, |
    std::bitset<8> set = 0b0000000;

    constexpr static std::bitset<8> down = 0b00001101;
    constexpr static std::bitset<8> up = 0b00110001;
    constexpr static std::bitset<8> left = 0b00010110;
    constexpr static std::bitset<8> right = 0b00101010;

    constexpr static std::bitset<8> shapes = 0b00111111;
};

constexpr void print_board(const std::vector<std::vector<trace>>& board) {
    for (const auto& l : board) {
        for (const auto& t : l) {
            std::bitset<8> sh = t.set & trace::shapes;
            if (sh.count() > 1) { std::print("."); continue; }
            if (sh.count() == 0) { std::print("#"); continue; }

            if (t.set.test(0)) { std::print("|"); continue; }
            if (t.set.test(1)) { std::print("-"); continue; }
            if (t.set.test(5)) { std::print("L"); continue; }
            if (t.set.test(4)) { std::print("J"); continue; }
            if (t.set.test(3)) { std::print("F"); continue; }
            if (t.set.test(2)) { std::print("7"); continue; }
        }
        std::print("\n");
    }
}

constexpr std::uint64_t solve_first(
    std::vector<std::vector<trace>>& board,
    std::queue<std::pair<int64_t, int64_t>>& q,
    int64_t base_cost
) {
    int64_t n = board.size(); int64_t m = board[0].size(), cost = base_cost;

    //print_board(board);

    constexpr int64_t dx[] = { 0, -1, 0, 1 };
    constexpr int64_t dy[] = { 1, 0, -1, 0 };
    constexpr std::bitset<8> loc[] = { trace::right, trace::up, trace::left, trace::down };
    constexpr std::bitset<8> oth[] = { trace::left, trace::down, trace::right, trace::up };

    while (!q.empty()) {
        auto [x, y] = q.front(); q.pop();

        std::vector<std::pair<int64_t, int64_t>> ch{};
        std::bitset<8> ob = board[x][y].set & trace::shapes;

        for (std::size_t k = 0; k < 4; k++) {
            int64_t nx = x + dx[k]; int64_t ny = y + dy[k];

            std::bitset<8> lo_sh = loc[k] & trace::shapes;
            std::bitset<8> ot_sh = oth[k] & trace::shapes;

            // if out of bounds, disable shapes
            if ((nx < 0 || ny < 0 || nx >= n || ny >= m)) {
                board[x][y].set &= (~lo_sh);
                continue;
            }

            std::bitset<8> ct = board[nx][ny].set & trace::shapes;

            // none of the shapes connect to me
            if ((board[nx][ny].set & ot_sh) == 0) {
                board[x][y].set &= (~lo_sh);
            } else if (ct.count() != 0 && (ct & ~ot_sh) == 0) {
                board[x][y].set &= (lo_sh | ~trace::shapes);
            }

            if (!board[nx][ny].set.test(6)) { ch.push_back({nx, ny}); }
        }

        auto nb = board[x][y].set & trace::shapes;

        if (nb != ob) {
            for (const auto& p : ch) { q.push(p); }

            //std::println("STEP:");
            //print_board(board);
        }

        board[x][y].set.reset(6);

        if (!board[x][y].set.test(7) && nb.count() == 1) {
            int64_t c = 0;
            if (nb.test(0)) {
                c = 2;
            } else if (nb.test(1)) {
                c = 3;
            } else if (nb.test(2)) {
                c = 7;
            } else if (nb.test(3)) {
                c = 5;
            } else if (nb.test(4)) {
                c = 13;
            } else if (nb.test(5)) {
                c = 11;
            }

            cost += c * (1 + x + (1000 * y));
            board[x][y].set.set(7);
        }
    }

    return cost;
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

    // maybe optimise this by using single vector and indexing via mdspan
    std::vector<std::vector<trace>> board;
    std::queue<std::pair<int64_t, int64_t>> q;
    int64_t base_cost = 0;

    for (const auto& line : reader) {
        //std::println("{}", std::string_view(reinterpret_cast<char*>(line.data()), line.size()));
        board.emplace_back(std::vector<trace>(line.size()));

        for (std::size_t y = 0; y < line.size(); y++) {
            trace ct;
            int64_t x = board.size();

            switch (line[y]) {
                case '#': {
                    break;
                }
                case '.': {
                    ct.set = 0b01111111; q.push({x-1, y});
                    break;
                }
                case 'F': {
                    ct.set.set(3); ct.set.set(7); base_cost += 5 * ( x + (1000 * y)); break;
                }
                case '7': {
                    ct.set.set(2); ct.set.set(7); base_cost += 7 * ( x + (1000 * y)); break;
                }
                case 'L': {
                    ct.set.set(5); ct.set.set(7); base_cost += 11 * ( x + (1000 * y)); break;
                }
                case 'J': {
                    ct.set.set(4); ct.set.set(7); base_cost += 13 * ( x + (1000 * y)); break;
                }
                case '-': {
                    ct.set.set(1); ct.set.set(7); base_cost += 3 * ( x + (1000 * y)); break;
                }
                case '|': {
                    ct.set.set(0); ct.set.set(7); base_cost += 2 * ( x + (1000 * y)); break;
                }
                default: {
                    std::unreachable();
                }
            }

            board[x-1][y] = ct;
        }
    }

    auto res = solve_first(board, q, base_cost);
    std::println("cost: {}", res);

    return 0;
}
