#include <unordered_set>
#include <expected>
#include <vector>
#include <string>
#include <print>

#include "ChunkedReader.hpp"

struct vec2 { std::int64_t x, y; };
constexpr vec2 operator-(vec2 a, vec2 b) { return {a.x - b.x, a.y - b.y}; }
constexpr vec2 operator+(vec2 a, vec2 b) { return {a.x + b.x, a.y + b.y}; }
constexpr bool operator==(vec2 a, vec2 b) { return a.x == b.x && a.y == b.y; }

struct Orientation {
    std::int64_t a, b, c, d;
    constexpr vec2 operator()(vec2 v) const { return {a * v.x + b * v.y, c * v.x + d * v.y}; }
};

constexpr std::array<Orientation, 8> orientations {{
    { 1,  0,  0,  1}, { 0, -1,  1,  0}, {-1,  0,  0, -1}, { 0,  1, -1,  0}, // rotations
    { 1,  0,  0, -1}, {-1,  0,  0,  1}, { 0,  1,  1,  0}, { 0, -1, -1,  0}, // mirrored
}};

constexpr Orientation find_orientation(std::array<vec2, 3> own, std::array<vec2, 3> target) {
    for (const auto& o : orientations) {
        if (o(own[1] - own[0]) == target[1] - target[0] && o(own[2] - own[0]) == target[2] - target[0]) {
            return o;
        }
    }
}

// first solution for the first part. second part below again solves the first part but i like my first version.
// its a breadth-first search from every border element at once making the center element the once with the greatest distance.
constexpr std::uint32_t find_center(const std::vector<std::vector<std::uint32_t>>& adj) {
    std::vector<std::uint32_t> border;
    for (std::uint32_t id = 0; id < adj.size(); ++id) {
        if (!adj[id].empty() && adj[id].size() < 4) {
            border.push_back(id);
        }
    }

    /*std::println("all sides: ");
    for (const auto& c : border) {
        std::println("{}", c);
    }*/

    std::vector<std::uint32_t> dist(adj.size(), 0);

    std::unordered_set<std::uint32_t> q, nq;

    for(const auto& b : border) { q.insert(b); }

    std::uint32_t d = 1;
    while (!q.empty()) {
        for (const auto& n : q) {
            dist[n] = d;
            for (const auto& o : adj[n]) {
                if (dist[o] == 0 && !q.contains(o) && !nq.contains(o)) {
                    nq.insert(o);
                }
            }
        }

        q.clear();
        q = nq;
        nq.clear();
        d+=1;
    }

    auto center = std::max_element(dist.begin(), dist.end());

    return std::distance(dist.begin(), center);
}

// solved part two. again breadth first search from one row so we can put a coordinate system on the light ids.
// then we just try every possible grid rotation until one fits
constexpr vec2 find_coordinates_of_id(const std::vector<std::vector<std::uint32_t>>& adj, std::uint32_t id) {
    std::uint32_t corner = 0;
    for (std::uint32_t i = 0; i < adj.size(); ++i) {
        if (!adj[i].empty() && adj[i].size() == 2) {
            corner = i;
            break;
        }
    }

    std::vector<std::uint32_t> border;
    std::vector<vec2> cords(adj.size(), {-1, -1});

    cords[corner] = vec2{0,0};
    cords[adj[corner][0]] = vec2{0,0};

    border.push_back(corner);
    border.push_back(adj[corner][0]);

    bool next_corner = false;
    std::uint32_t x = 1;
    while (!next_corner) {
        std::uint32_t cur = border.back(), prev = border[border.size() - 2];
        for (const auto& neig : adj[cur]) {
            if (neig == prev) {
                continue;
            }

            if (adj[neig].size() < 4) {
                cords[neig] = vec2{++x,0};
                border.push_back(neig);
            }

            if (adj[neig].size() == 2) {
                next_corner = true;
            }
        }
    }

    /*std::println("one border: ");
    for (const auto& c : border) {
        std::println("{}", c);
    }*/

    // bfs line-per-line and give cords
    std::unordered_set<std::uint32_t> q, nq;

    for(const auto& b : border) { q.insert(b); }

    while (!q.empty()) {
        for (const auto& n : q) {
            //dist[n] = d;
            for (const auto& o : adj[n]) {
                if (cords[o] == vec2{-1, -1} && !q.contains(o) && !nq.contains(o)) {
                    cords[o] = vec2{cords[n].x, cords[n].y+1};
                    nq.insert(o);
                }
            }
        }

        q.clear();
        q = nq;
        nq.clear();
    }

    /*for (std::size_t i = 0; i < cords.size(); i++) {
        std::println("{}: ({}, {})", i, cords[i].first, cords[i].second);
    }*/

    // center test
    auto center = std::find_if(cords.begin(), cords.end(), [&](auto& cpair) {
        return cpair.x == (border.size()-1)/2 && cpair.y == (border.size()-1)/2;
    });

    std::println("center: {}", std::distance(cords.begin(), center));

    std::println("{}: ({}, {})", 1, cords[1].x, cords[1].y);
    std::println("{}: ({}, {})", 2, cords[2].x, cords[2].y);
    std::println("{}: ({}, {})", 3, cords[3].x, cords[3].y);
    std::println("{}: ({}, {})", id, cords[id].x, cords[id].y);

    std::array<vec2, 3> own {};
    own = {cords[1], cords[2], cords[3]};

    std::array<vec2, 3> target {vec2{47,30}, vec2{29,59}, vec2{56,35}};
    own = {cords[1], cords[2], cords[3]};

    // just try every possible grid rotation
    auto o = find_orientation(own, target);
    vec2 result = target[0] + (o)(cords[id] - own[0]);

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

    std::vector<std::vector<std::uint32_t>> adj;
    for (const auto& line : reader) {
        if (line[0] == '#') continue;

        //std::println("{}", std::string_view(reinterpret_cast<char*>(line.data()), line.size()));

        std::size_t i = 0;
        std::uint32_t n1 = 0;
        while (line[i] != '-') {
            n1 *= 10;
            n1 += (line[i] - '0');
            i++;
        }

        if (n1 >= adj.size()) adj.resize(n1 + 1);

        i += 1;

        std::uint32_t n = 0;
        for (; i < line.size(); i++) {
            if (line[i] != ',') {
                n *= 10;
                n += (line[i] - '0');
            } else {
                if (n >= adj.size()) adj.resize(n + 1);
                adj[n1].push_back(n);
                adj[n].push_back(n1);
                n = 0;
            }
        }

        if (n >= adj.size()) adj.resize(n + 1);
        adj[n1].push_back(n);
        adj[n].push_back(n1);
    }

    std::println("center: {}", find_center(adj));

    auto cords = find_coordinates_of_id(adj, 2026);
    std::println("cords of light {}: {},{}", 2026, cords.x, cords.y);

    return 0;
}
