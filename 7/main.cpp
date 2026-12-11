#include <unordered_map>
#include <expected>
#include <variant>
#include <vector>
#include <string>
#include <print>

#include "ChunkedReader.hpp"

struct vec2 { std::int64_t x, y; };
constexpr vec2 operator-(vec2 a, vec2 b) { return {a.x - b.x, a.y - b.y}; }
constexpr vec2 operator+(vec2 a, vec2 b) { return {a.x + b.x, a.y + b.y}; }
constexpr bool operator==(vec2 a, vec2 b) { return a.x == b.x && a.y == b.y; }

struct Matrix {
    std::size_t rows, cols;
    std::vector<double> a;
    std::vector<double> bx, by;

    double& at(std::size_t r, std::size_t c) { return a[c * rows + r]; }
};

struct Term { std::size_t var; double coef; };
struct Equation { std::vector<Term> terms; vec2 rhs; };

struct System {
    std::vector<Equation> equations;
    std::unordered_map<std::string, std::size_t> ids;
};

struct at { std::string id; vec2 pos; };
struct from { std::string origin, dest; vec2 off; };
struct between { std::string id1, id2; };

using cmd = std::variant<at, from, between>;

constexpr vec2 parse_vec2(const std::span<unsigned char>& line, std::size_t& i) {
    vec2 res = {0, 0};
    std::int64_t neg = 1;

    if (line[i] == '-') { neg = -1; i += 1; }
    if (line[i] == '+') { neg = 1; i += 1; }

    while (line[i] != ',') {
        res.x *= 10;
        res.x += (line[i] - '0');
        i += 1;
    }

    res.x *= neg;
    i += 1;

    if (line[i] == '-') { neg = -1; i += 1; }
    if (line[i] == '+') { neg = 1; i += 1; }

    while (i < line.size() && line[i] != ' ') {
        res.y *= 10;
        res.y += (line[i] - '0');
        i += 1;
    }

    res.y *= neg;

    return res;
}

constexpr std::string parse_id(const std::span<unsigned char>& line, std::size_t& i) {
    auto start = i;
    while (i < line.size() && line[i] != ' ') { i++; }
    return std::string(reinterpret_cast<const char*>(line.data()) + start, i - start);
}

constexpr void parse_line(
    const std::span<unsigned char>& line,
    std::unordered_map<std::string, cmd>& m
) {
    std::size_t i = 0;

    std::string id = parse_id(line, i);

    i += 4; // skip " is "

    switch (line[i]) {
        case 'a': {
            i += 3; // skip "at "
            at at = { id, parse_vec2(line, i) };
            m[id] = at;
            break;
        }
        case '+':
        case '-': {
            from f { "", id, parse_vec2(line, i)};
            i += 6; // skip " from "
            f.origin = parse_id(line, i);
            m[id] = f;
            break;
        }
        case 'b': {
            i += 8; // skip "between "
            auto id1 = parse_id(line, i);
            between b { id1, "" };
            i += 5; // skip " and "
            auto id2 = parse_id(line, i);
            b.id2 = id2;
            m[id] = b;
            break;
        }
        default: std::unreachable();
    }
}

std::size_t id_of(System& sys, std::string name) {
    return sys.ids.try_emplace(std::move(name), sys.ids.size()).first->second;
}

void parse_line(const std::span<unsigned char>& line, System& sys) {
    std::size_t i = 0;
    auto self = id_of(sys, parse_id(line, i));
    i += 4; // skip " is "

    switch (line[i]) {
        case 'a': {
            i += 3; // skip "at "
            sys.equations.push_back({ {{self, 1}}, parse_vec2(line, i) });
            break;
        }
        case '+':
        case '-': {
            auto d = parse_vec2(line, i);
            i += 6; // skip " from "
            auto other = id_of(sys, parse_id(line, i));
            sys.equations.push_back({ {{self, 1}, {other, -1}}, d });
            break;
        }
        case 'b': {
            i += 8;
            auto a = id_of(sys, parse_id(line, i));
            i += 5; // skip " and "
            auto b = id_of(sys, parse_id(line, i));
            sys.equations.push_back({ {{self, 2}, {a, -1}, {b, -1}}, {0, 0} });
            break;
        }
        default:
            std::unreachable();
    }
}

Matrix build_matrix(const System& sys) {
    Matrix m{ sys.equations.size(), sys.ids.size(), {}, {}, {} };
    m.a.assign(m.rows * m.cols, 0.0);
    m.bx.resize(m.rows);
    m.by.resize(m.rows);

    for (std::size_t r = 0; r < m.rows; ++r) {
        const auto& eq = sys.equations[r];
        for (const auto& t : eq.terms) {
            m.at(r, t.var) = t.coef;
        }
        m.bx[r] = static_cast<double>(eq.rhs.x);
        m.by[r] = static_cast<double>(eq.rhs.y);
    }
    return m;
}

// solution for part 1, just dfs on a tree like structure
constexpr vec2 solve(std::unordered_map<std::string, cmd>& m, const std::string& id) {
    return std::visit([&](auto&& arg) -> vec2 {
        using T = std::decay_t<decltype(arg)>;
        if constexpr (std::is_same_v<T, at>) {
            //std::println("{} is at {},{}", shovel, arg.pos.x, arg.pos.y);
            return arg.pos;
        } else if constexpr (std::is_same_v<T, from>) {
            auto pos = solve(m, arg.origin);
            //std::println("{} is {},{} from {}", id, arg.pos.x, arg.pos.y, arg.origin);
            return arg.off + pos;
        } else if constexpr (std::is_same_v<T, between>) {
            auto pos1 = solve(m, arg.id1);
            auto pos2 = solve(m, arg.id2);
            //std::println("{} is between {} and {}", id, arg.id1, arg.id2);
            return vec2 { (pos1.x + pos2.x) / 2, (pos1.y + pos2.y) / 2};
        } else {
            std::unreachable();
        }
    }, m[id]);
}

std::vector<std::optional<std::size_t>> gauss_jordan(Matrix& m) {
    constexpr double eps = 1e-9;
    std::vector<std::optional<std::size_t>> pivot_row(m.cols);
    std::vector<double> factor(m.rows);
    std::size_t r = 0;

    for (std::size_t c = 0; c < m.cols && r < m.rows; ++c) {
        // pivot
        std::size_t p = r;
        for (std::size_t i = r + 1; i < m.rows; ++i) {
            if (std::abs(m.at(i, c)) > std::abs(m.at(p, c))) { p = i; }
        }
        if (std::abs(m.at(p, c)) < eps) continue;

        if (p != r) {
            for (std::size_t cc = 0; cc < m.cols; ++cc) {
                std::swap(m.at(p, cc), m.at(r, cc));
            }
            std::swap(m.bx[p], m.bx[r]);
            std::swap(m.by[p], m.by[r]);
        }

        // scale the pivot row so the pivot becomes 1
        const double inv = 1.0 / m.at(r, c);
        for (std::size_t cc = 0; cc < m.cols; ++cc) {
            m.at(r, cc) *= inv;
        }
        m.bx[r] *= inv;
        m.by[r] *= inv;

        for (std::size_t i = 0; i < m.rows; ++i) {
            factor[i] = (i == r) ? 0.0 : m.at(i, c);
        }

        // eliminate: column by column
        for (std::size_t cc = 0; cc < m.cols; ++cc) {
            const double pr = m.at(r, cc);
            if (pr == 0.0) continue;
            double* col = &m.a[cc * m.rows];
            for (std::size_t i = 0; i < m.rows; ++i) {
                col[i] -= factor[i] * pr;
            }
        }

        for (std::size_t i = 0; i < m.rows; ++i) {
            m.bx[i] -= factor[i] * m.bx[r];
            m.by[i] -= factor[i] * m.by[r];
        }

        pivot_row[c] = r;
        ++r;
    }
    return pivot_row;
}

std::optional<vec2> position_of(
    const System& sys,
    Matrix& m,
    const std::vector<std::optional<std::size_t>>& pivot_row,
    const std::string& name
) {
    auto it = sys.ids.find(name);
    if (it == sys.ids.end()) { return std::nullopt; }
    const auto c = it->second;
    if (!pivot_row[c]) { return std::nullopt; }
    const auto r = *pivot_row[c];

    for (std::size_t cc = 0; cc < m.cols; ++cc) {
        if (cc != c && std::abs(m.at(r, cc)) > 1e-9) {
            return std::nullopt;
        }
    }

    return vec2{ std::llround(m.bx[r]), std::llround(m.by[r]) };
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

    std::unordered_map<std::string, cmd> m;
    System sys;
    for (const auto& line : reader) {
        //std::println("{}", std::string_view(reinterpret_cast<char*>(line.data()), line.size()));

        parse_line(line, m);
        parse_line(line, sys);
    }

    /*std::string shovel = "SHOVEL";
    std::visit([&](auto&& arg) {
        using T = std::decay_t<decltype(arg)>;
        if constexpr (std::is_same_v<T, at>)
            std::println("{} is at {},{}", shovel, arg.pos.x, arg.pos.y);
        else if constexpr (std::is_same_v<T, from>)
            std::println("{} is {},{} from {}", shovel, arg.pos.x, arg.pos.y, arg.origin);
        else if constexpr (std::is_same_v<T, between>)
            std::println("{} is between {} and {}", shovel, arg.id1, arg.id2);
        else
            static_assert(false, "non-exhaustive visitor!");
    }, m["SHOVEL"]);*/

    // solution for first part: basically build a tree and search it
    auto shovel_pos = solve(m, "SHOVEL");
    std::println("shovel pos: {},{}", shovel_pos.x, shovel_pos.y);

    auto mat = build_matrix(sys);
    const auto pivot_row = gauss_jordan(mat);
    auto p = position_of(sys, mat, pivot_row, "X");
    std::println("X pos: {},{}", p->x, p->y);

    return 0;
}
