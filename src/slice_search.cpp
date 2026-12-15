// Enumerate possible radius-two covers of the ternary six-cube.
// See docs/SLICE_SEARCH.md for the reductions and the output format.
#include "ternary_cover.hpp"
#include <array>
#include <bit>
#include <iostream>
#include <numeric>
#include <set>

namespace {
using std::array;
using std::cout;
using std::vector;
using Count = std::uint64_t;
constexpr int tail = 243;
constexpr int space = 729;
void require(bool ok, const char* why) {
    if (!ok) {
        throw std::runtime_error(why);
    }
}

int distance(int x, int y) {
    return ternary_cover::hamming_distance(x, y);
}
// The 243-bit universe is stored in four limbs. No bit at index >= 243 is set.
struct Set {
    array<std::uint64_t, 4> a{};
    void put(int i) { a[i / 64] |= std::uint64_t{1} << (i % 64); }
    bool has(int i) const { return (a[i / 64] >> (i % 64)) & 1; }
    void clear(int i) { a[i / 64] &= ~(std::uint64_t{1} << (i % 64)); }
    Set join(const Set& b) const {
        Set r;
        for (int i = 0; i < 4; ++i) {
            r.a[i] = a[i] | b.a[i];
        }
        return r;
    }
    bool empty() const { return !(a[0] | a[1] | a[2] | a[3]); }
    int first() const {
        for (int i = 0; i < 4; ++i) {
            if (a[i]) {
                return 64 * i + std::countr_zero(a[i]);
            }
        }
        return -1;
    }
    int count() const {
        return std::popcount(a[0]) + std::popcount(a[1]) + std::popcount(a[2]) +
               std::popcount(a[3]);
    }
    Set minus(const Set& b) const {
        Set r;
        for (int i = 0; i < 4; ++i) {
            r.a[i] = a[i] & ~b.a[i];
        }
        return r;
    }
    Set intersect(const Set& b) const {
        Set r;
        for (int i = 0; i < 4; ++i) {
            r.a[i] = a[i] & b.a[i];
        }
        return r;
    }
};

struct Cube {
    Set all;
    array<Set, tail> b1{}, b2{};
    int dist[tail][tail]{};
    Cube() {
        for (int x = 0; x < tail; ++x) {
            all.put(x);
            for (int y = 0; y < tail; ++y) {
                int d = distance(x, y);
                dist[x][y] = d;
                if (d <= 1) {
                    b1[x].put(y);
                }
                if (d <= 2) {
                    b2[x].put(y);
                }
            }
            require(b1[x].count() == 11 && b2[x].count() == 51, "ball sizes");
        }
    }
};
const Cube cube;
struct Board {
    Set inner, need_two, need_one;

    Board add(int v) const {
        const Set& out = cube.b2[v];
        return {inner.minus(cube.b1[v]), need_two.minus(out),
                need_one.minus(out).join(need_two.intersect(out).minus(cube.b1[v]))};
    }
};

int holes(const vector<int>& code) {
    int k = 0;
    for (int z = 0; z < space; ++z) {
        bool h = false;
        for (int x : code) {
            if (distance(z, x) <= 2) {
                h = true;
                break;
            }
        }
        k += !h;
    }
    return k;
}

constexpr int factorial[6] = {1, 1, 2, 6, 24, 120};
constexpr int group = 933120; // 5! * 6^5
using Row = array<int, 5>;
struct Anchors {
    int m;
    vector<Row> partitions;
    int image[120][41]{}, permutations = 0;
    Row col{};
    Count weight = 0;
    int count = 0;
    void generate(int i, Row p, int high) {
        if (i == m) {
            partitions.push_back(p);
            return;
        }
        for (int c = 0; c <= std::min(2, high + 1); ++c) {
            p.at(static_cast<std::size_t>(i)) = c;
            generate(i + 1, p, std::max(high, c));
        }
    }
    explicit Anchors(int a) : m(a) {
        require(2 <= a && a <= 5, "group size");
        generate(0, {}, -1);
        require(partitions.size() <= 41, "partition count");
        Row pi{0, 1, 2, 3, 4};
        do {
            for (int j = 0; j < int(partitions.size()); ++j) {
                int t = 0;
                int rank[3] = {-1, -1, -1};
                Row y{};
                for (int r = 0; r < m; ++r) {
                    int z = partitions[j][pi[r]];
                    if (rank[z] < 0) {
                        rank[z] = t++;
                    }
                    y[r] = rank[z];
                }
                auto it = std::find(partitions.begin(), partitions.end(), y);
                require(it != partitions.end(), "missing partition");
                image[permutations][j] = int(it - partitions.begin());
            }
            ++permutations;
        } while (std::next_permutation(pi.begin(), pi.begin() + m));
    }
    // Visit every sorted multiset of five column partitions. Row
    // permutations act on these multisets. At a least representative
    // count all ties and recover its labelled multiplicity.
    template <class Visit>
    void each(int depth, int begin, const Visit& visit) {
        if (depth < 5) {
            for (int j = begin; j < int(partitions.size()); ++j) {
                col[depth] = j;
                each(depth + 1, j, visit);
            }
            return;
        }
        int ties = 0;
        for (int p = 0; p < permutations; ++p) {
            Row y{};
            for (int j = 0; j < 5; ++j) {
                y[j] = image[p][col[j]];
            }
            std::sort(y.begin(), y.end());
            if (y < col) {
                return;
            }
            if (y == col) {
                ++ties;
            }
        }
        Row w{};
        for (int j = 0; j < 5; ++j) {
            for (int i = 0; i < m; ++i) {
                w[i] = 3 * w[i] + partitions[col[j]][i];
            }
        }
        for (int i = 0; i < m; ++i) {
            for (int j = 0; j < i; ++j) {
                if (w[i] == w[j]) {
                    return;
                }
            }
        }
        int stabilizer = ties;
        for (int j = 0; j < 5;) {
            int b = j;
            do {
                if (col[j] == 0) {
                    stabilizer *= 2; // permute the unused letters
                }
                ++j;
            } while (j < 5 && col[j] == col[b]);
            stabilizer *= factorial[j - b];
        }
        require(stabilizer > 0 && group % stabilizer == 0, "stabilizer");
        weight += group / stabilizer;
        ++count;
        visit(w);
    }
};

// For each mixed multiset normalize the first block to include zero.
// After a choice of its preimage, 5! coordinate permutations and 2^5
// nonzero-symbol swaps give all such isometries.
using Record = array<int, 16>;
struct Images {
    int shift[tail][tail]{};
    array<array<std::uint8_t, tail>, 3840> maps{};
    Images() {
        for (int x = 0; x < tail; ++x) {
            for (int y = 0; y < tail; ++y) {
                int t = 0, u = x, v = y;
                for (int f = 1; f < tail; f *= 3, u /= 3, v /= 3) {
                    t += f * ((v % 3 - u % 3 + 3) % 3);
                }
                shift[x][y] = t;
            }
        }
        Row pi{0, 1, 2, 3, 4};
        int count = 0;
        do {
            for (int flips = 0; flips < 32; ++flips) {
                for (int x = 0; x < tail; ++x) {
                    auto digits = ternary_cover::decode(x);
                    int y = 0;
                    for (int i = 0; i < 5; ++i) {
                        int v = digits[pi[i] + 1];
                        y = 3 * y + ((flips >> i) & 1 ? (3 - v) % 3 : v);
                    }
                    maps[count][x] = static_cast<std::uint8_t>(y);
                }
                ++count;
            }
        } while (std::next_permutation(pi.begin(), pi.end()));
        require(count == 3840, "suffix maps");
    }
    static void order(Record& z, int begin, int end) {
        for (int i = begin + 1; i < end; ++i) {
            int x = z[i], j = i;
            while (j > begin && z[j - 1] > x) {
                z[j] = z[j - 1];
                --j;
            }
            z[j] = x;
        }
    }
    Record least(const int* w, int a, int k) const {
        require(a >= 2 && a <= 5 && k >= 15 && k <= 16, "catalogue dimensions");
        Record best{}, z{};
        best.fill(tail);
        for (int s = 0; s < a; ++s) {
            const auto& t = shift[w[s]];
            for (const auto& op : maps) {
                for (int i = 0; i < a; ++i) {
                    z[i] = op[t[w[i]]];
                }
                order(z, 0, a);
                if (std::lexicographical_compare(best.begin(), best.begin() + a, z.begin(),
                                                 z.begin() + a)) {
                    continue;
                }
                for (int i = a; i < k; ++i) {
                    z[i] = op[t[w[i]]];
                }
                order(z, a, k);
                if (z < best) {
                    best = z;
                }
            }
        }
        return best;
    }
};
const Images images;
struct Solve {
    std::set<Record> catalogue;
    Set symbol[15];
    int a = 0, k = 16;
    int w[18]{};
    unsigned levels[18][15]{};
    unsigned mark[tail][5]{};
    Count padded = 0, successes = 0;
    bool control = false;

    Solve() {
        for (int i = 0; i < tail; ++i) {
            for (int j = 0, t = i; j < 5; ++j, t /= 3) {
                mark[i][j] = unsigned(3 * j + t % 3);
                symbol[mark[i][j]].put(i);
            }
        }
    }
    // Each of the fifteen symbol classes in the other five columns has
    // at least a rows; a is the least over all columns and symbols.
    bool push(int n, int u) {
        w[n] = u;
        std::copy_n(levels[n], 15, levels[n + 1]);
        for (unsigned i : mark[u]) {
            if (++levels[n + 1][i] > unsigned(k - 2 * a)) {
                return false;
            }
        }
        int left = k - 1 - n;
        if (left >= a) {
            return true;
        }
        for (int i = 0; i < 15; ++i) {
            if (int(levels[n + 1][i]) + left < a) {
                return false;
            }
        }
        return true;
    }
    bool color() {
        if (!control) {
            ++padded;
            catalogue.insert(images.least(w, a, k));
        }
        int m = k - a;
        vector<unsigned> both;
        for (int target = 0; target < tail; ++target) {
            bool hit = false;
            unsigned mask = 0;
            for (int i = 0; i < k; ++i) {
                int h = cube.dist[target][w[i]];
                if (h <= 1) {
                    hit = true;
                    break;
                }
                if (i >= a && h == 2) {
                    mask |= 1u << (i - a);
                }
            }
            if (hit) {
                continue;
            }
            require(std::popcount(mask) >= 2, "contact invariant");
            both.push_back(mask);
        }
        for (int i = 0; i < m; ++i) {
            for (int j = 0; j < i; ++j) {
                if (w[a + i] == w[a + j]) {
                    both.push_back((1u << i) | (1u << j));
                }
            }
        }
        std::sort(both.begin(), both.end(), [](unsigned x, unsigned y) {
            return std::popcount(x) < std::popcount(y);
        });
        for (unsigned b = 1; b < (1u << m); b += 2) {
            if (std::popcount(b) < a || std::popcount(b) > m - a) {
                continue;
            }
            bool pass = true;
            for (auto h : both) {
                if (!(b & h) || !(~b & h)) {
                    pass = false;
                    break;
                }
            }
            if (!pass) {
                continue;
            }
            vector<int> candidate(w, w + k);
            for (int i = 0; i < m; ++i) {
                candidate[a + i] += (1 + int((b >> i) & 1)) * tail;
            }
            std::sort(candidate.begin(), candidate.end());
            require(std::adjacent_find(candidate.begin(), candidate.end()) ==
                        candidate.end(),
                    "duplicated point");
            require(holes(candidate) == 0, "false cover");
            if (!control) {
                cout << "cover";
                for (int x : candidate) {
                    cout << ' ' << x;
                }
                cout << '\n' << std::flush;
                throw std::runtime_error("new cover");
            }
            ++successes;
            return true;
        }
        return false;
    }
    void fill(int n, Set choices) {
        if (n == k) {
            color();
            return;
        }
        while (!choices.empty()) {
            int v = choices.first();
            if (push(n, v)) {
                fill(n + 1, choices);
            }
            choices.clear(v);
        }
    }

    // Choose a target in the prefix-zero slice or an unmet demand of
    // prefixes one and two. Partition completions by their first
    // contributing center. Further copies are still allowed.
    void search(int n, Board state, Set pool) {

        int r = k - n;
        int need = state.inner.count();
        if (need > r * 11 || 2 * state.need_two.count() + state.need_one.count() > r * 62) {
            return;
        }
        if (!need && state.need_two.empty() && state.need_one.empty()) {

            fill(n, pool);
            return;
        }
        if (!r) {
            return;
        }
        if (n > a) {
            for (unsigned i : mark[w[n - 1]]) {
                if (levels[n][i] == unsigned(k - 2 * a)) {
                    pool = pool.minus(symbol[i]);
                }
            }
        } else {
            for (int i = 0; i < 15; ++i) {
                if (levels[n][i] == unsigned(k - 2 * a)) {
                    pool = pool.minus(symbol[i]);
                }
            }
        }
        if (r <= a) {
            for (int i = 0; i < 15; ++i) {
                if (int(levels[n][i]) + r == a) {
                    pool = pool.intersect(symbol[i]);
                }
            }
        }
        Set candidates;
        int best = 10000;
        if (need) {
            Set pack = state.inner;
            int length = 0;
            while (!pack.empty()) {
                int x = pack.first();
                pack = pack.minus(cube.b2[x]);
                if (++length > r) {
                    return;
                }
            }
            // Test a second distance-three packing with few-neighbor pivots.
            Set hard = state.inner;
            int hardcount = 0;
            while (!hard.empty()) {
                if (++hardcount > r) {
                    return;
                }
                int x = hard.first(), low = 52;
                auto p = hard;
                for (int j = 0; j < 6 && !p.empty(); ++j) {
                    int q = p.first();
                    p.clear(q);
                    int gain = hard.intersect(cube.b2[q]).count();
                    if (gain < low) {
                        x = q;
                        low = gain;
                    }
                    if (low == 1) {
                        break;
                    }
                }
                hard = hard.minus(cube.b2[x]);
            }
            // Break ties on the number of compatible centers by local density.
            Set test = state.inner;
            while (!test.empty()) {
                int q = test.first();
                test.clear(q);
                auto options = pool.intersect(cube.b1[q]);
                int c = options.count();
                if (!c) {
                    return;
                }
                int val = 30 * c + cube.b2[q].intersect(state.inner).count();
                if (val < best) {
                    best = val;
                    candidates = options;
                }
            }
        } else {

            auto queries = state.need_one.join(state.need_two);
            while (!queries.empty()) {
                int y = queries.first();
                queries.clear(y);
                auto options = pool.intersect(
                    (r == 1 && state.need_two.has(y)) ? cube.b1[y] : cube.b2[y]);
                int c = options.count();
                if (!c) {
                    return;
                }
                if (c < best) {
                    candidates = options;
                    best = c;
                }
            }
        }
        while (!candidates.empty()) {
            int v = candidates.first();
            candidates.clear(v);
            if (push(n, v)) {
                search(n + 1, state.add(v), pool);
            }
            pool.clear(v);
        }
    }

    Board state() const {
        Set inner = cube.all, rest = cube.all;
        for (int j = 0; j < a; ++j) {
            inner = inner.minus(cube.b2[w[j]]);
            rest = rest.minus(cube.b1[w[j]]);
        }
        return {inner, rest, Set{}};
    }
    void run(int size, int first) {
        a = first;
        k = size;
        Anchors enumerate(a);
        enumerate.each(0, 0, [&](const Row& item) {
            for (int i = 0; i < a; ++i) {
                require(push(i, item[i]), "anchor capacity");
            }
            search(a, state(), cube.all);
        });
        Count choose = 1;
        for (int i = 1; i <= a; ++i) {
            choose = choose * (tail + 1 - i) / i;
        }
        require(choose == enumerate.weight, "orbit count");
        cout << "size " << k << " group " << a << " anchors " << enumerate.count
             << " weight " << choose << " lists " << padded << " classes "
             << catalogue.size() << '\n';
        for (const auto& z : catalogue) {
            cout << "check " << a;
            for (int i = 0; i < k; ++i) {
                cout << " " << ternary_cover::format_word(z[i]).substr(1);
            }
            cout << "\n";
        }
        cout.flush();
    }
    // Feed the actual centers of a known cover to the same branching
    // procedure. Restrict only its pool of small suffixes. The final
    // two prefixes must be reconstructed, even in this control.
    void recover(const vector<int>& big, const vector<int>& little) {
        a = int(big.size());
        k = 17;
        control = true;
        Set pool;
        for (int i = 0; i < a; ++i) {
            require(push(i, big[i]), "control group");
        }
        for (int x : little) {
            pool.put(x);
        }
        search(a, state(), pool);
        require(successes > 0, "17-center positive control failed");
    }
};

void controls(const std::string& file) {
    vector<int> code = ternary_cover::read_code(file);
    require(code.size() == 17 && holes(code) == 0, "upper-bound input");
    for (int i = 0; i < 17; ++i) {
        auto small = code;
        small.erase(small.begin() + i);
        require(holes(small) > 0, "covered after deletion");
    }
    int least = 18;
    int counts[6][3]{};
    for (int v : code) {
        auto t = ternary_cover::decode(v);
        for (int j = 0; j < 6; ++j) {
            ++counts[j][t[j]];
        }
    }
    for (auto& c : counts) {
        for (int s : c) {
            least = std::min(least, s);
        }
    }
    int tests = 0;
    for (int j = 0; j < 6; ++j) {
        for (int x = 0; x < 3; ++x) {
            if (counts[j][x] == least) {
                vector<int> big, little;
                for (int v : code) {
                    auto t = ternary_cover::decode(v);
                    int y = 0;
                    for (int h = 0; h < 6; ++h) {
                        if (h != j) {
                            y = 3 * y + t[h];
                        }
                    }
                    (t[j] == x ? big : little).push_back(y);
                }
                Solve{}.recover(big, little);
                ++tests;
            }
        }
    }
    require(tests > 0, "no positive slice");
    cout << "controls 729 targets 17 deletions " << tests << " recovered\n";
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 2 || argc == 3,
                "usage: slice_search REFERENCE [15|16|--self-test-only]");
        controls(argv[1]);
        std::string opt = argc == 3 ? argv[2] : "16";
        if (opt == "--self-test-only") {
            return 0;
        }
        require(opt == "15" || opt == "16", "unsupported size");
        int size = std::stoi(opt);
        for (int a = 2; a <= 5; ++a) {
            Solve{}.run(size, a);
        }
        cout << "no covering with " << size << " centers\n";
        return 0;
    } catch (const std::exception& err) {
        std::cerr << err.what() << '\n';
        return 1;
    }
}
