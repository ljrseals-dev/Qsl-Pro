#include <qsl/transition.hpp>
#include <cstdio>
#include <cstdlib>

#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); std::exit(1); } } while (0)

static bool near(double a, double b, double e) { return std::fabs(a - b) <= e; }

int main() {
    CHECK(near(qsl::saturation(0.0).alpha, qsl::kPi / 2, 1e-9));
    CHECK(near(qsl::saturation(0.0).r_star, 1.0, 1e-9));
    CHECK(qsl::bound(1.0, 3.0) == 0.0);
    for (double d : {0.001, 0.1, 0.5, 0.9, 0.99, 0.9999}) {
        const auto s = qsl::saturation(d);
        // alpha matches a brute-force scan
        const double lo = 0.5 * (1 - std::sqrt(d));
        double best = 1e9;
        for (int i = 0; i <= 200000; ++i)
            best = std::min(best, qsl::two_level(d, lo + (0.5 - lo) * i / 200000));
        CHECK(s.alpha <= best * (1 + 1e-12));                  // never above the scan
        CHECK(best - s.alpha <= 2e-3 * s.alpha);               // scan grid is coarse near delta = 1
        // value and slope continuity at r = 1 and r = r*
        for (double r : {1.0, s.r_star}) {
            const double h = 1e-7 * r;  // one-sided error shrinks with h
            const double l = (qsl::bound(d, r, s) - qsl::bound(d, r - h, s)) / h;
            const double u = (qsl::bound(d, r + h, s) - qsl::bound(d, r, s)) / h;
            CHECK(near(qsl::bound(d, r - 1e-9, s), qsl::bound(d, r + 1e-9, s), 1e-7));
            CHECK(near(l, u, 1e-3 * (std::fabs(l) + std::fabs(u)) + 1e-5));
        }
        // never increases with r
        double prev = 1e300;
        for (double r = 0.05; r < 3 * s.r_star; r *= 1.02) {
            const double t = qsl::bound(d, r, s);
            CHECK(t <= prev + 1e-12);
            prev = t;
        }
    }
    qsl::Transition t;
    for (int i = 0; i < 10000; ++i) t.advance(0.016, 0.5, 1.0, 1.0, 0.25);
    CHECK(t.progress == 1.0);
    CHECK(std::isinf(qsl::min_time(0.0, 1.0, 0.5)));
    std::puts("all tests passed");
}
