#include <qsl/pro/profile.hpp>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <random>
#include <tuple>

#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); std::exit(1); } } while (0)
using namespace qsl::pro;

static Mesh cube(int n) {
    Mesh m; std::map<std::tuple<int, int, int>, std::size_t> ids;
    for (int axis = 0; axis < 3; ++axis) for (int side = 0; side < 2; ++side) {
        auto id = [&](int i, int j) {
            int p[3]; p[axis] = side * n; p[(axis + 1) % 3] = i; p[(axis + 2) % 3] = j;
            auto [it, fresh] = ids.try_emplace({p[0], p[1], p[2]}, m.v.size());
            if (fresh) m.v.push_back({double(p[0]) / n, double(p[1]) / n, double(p[2]) / n});
            return it->second;
        };
        for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j) {
            const auto a = id(i, j), b = id(i + 1, j), c = id(i + 1, j + 1), d = id(i, j + 1);
            if (side) { m.f.push_back({a, b, c}); m.f.push_back({a, c, d}); }
            else { m.f.push_back({a, c, b}); m.f.push_back({a, d, c}); }
        }
    }
    return m;
}
static double normal_error(const Mesh& m, const Mesh& truth) {
    double s = 0;
    for (std::size_t i = 0; i < m.f.size(); ++i)
        s += std::acos(std::clamp(dot(face_normal(m, m.f[i]), face_normal(truth, truth.f[i])), -1.0, 1.0));
    return s / m.f.size() * 180 / qsl::kPi;
}
static double rms(const Mesh& m, const Mesh& truth) {
    double s = 0;
    for (std::size_t i = 0; i < m.v.size(); ++i) { const auto d = m.v[i] - truth.v[i]; s += dot(d, d); }
    return std::sqrt(s / m.v.size());
}
static void laplacian(Mesh& m, int iterations) {
    for (int it = 0; it < iterations; ++it) {
        std::vector<Vec3> sum(m.v.size()); std::vector<int> count(m.v.size());
        for (auto& t : m.f)
            for (auto [a, b] : {std::pair{t.a, t.b}, {t.b, t.c}, {t.c, t.a}}) {
                sum[a] = sum[a] + m.v[b]; ++count[a]; sum[b] = sum[b] + m.v[a]; ++count[b];
            }
        for (std::size_t i = 0; i < m.v.size(); ++i)
            m.v[i] = m.v[i] * 0.5 + sum[i] * (0.5 / count[i]);
    }
}

int main() {
    const Mesh truth = cube(16);
    for (unsigned seed : {1u, 2u, 3u}) {
        std::mt19937 rng(seed);
        std::normal_distribution<double> g(0, 0.15 / 16);
        Mesh noisy = truth;
        for (auto& v : noisy.v) v = v + Vec3{g(rng), g(rng), g(rng)};
        Mesh ours = noisy, lap = noisy;
        denoise(ours, {});
        laplacian(lap, 10);
        std::printf("seed %u  normal error deg: noisy %.2f  laplacian %.2f  qslpro %.2f | rms: %.5f %.5f %.5f\n",
                    seed, normal_error(noisy, truth), normal_error(lap, truth), normal_error(ours, truth),
                    rms(noisy, truth), rms(lap, truth), rms(ours, truth));
        CHECK(normal_error(ours, truth) < normal_error(noisy, truth));
        CHECK(normal_error(ours, truth) < normal_error(lap, truth));
    }
    Image im{32, 32, {}};
    for (int i = 0; i < 32 * 32 * 3; ++i) im.rgb.push_back(float((i * 37) % 101) / 100.0f);
    Image same = im;
    develop(same, {});
    for (std::size_t i = 0; i < im.rgb.size(); ++i) CHECK(std::fabs(same.rgb[i] - im.rgb[i]) < 2e-3);
    Image dark{8, 8, std::vector<float>(192, 0.1f)};
    DevelopSettings lift; lift.shadows = 60;
    develop(dark, lift);
    CHECK(dark.rgb[0] > 0.1f);
    FadeSettings f; double p = 0;
    advance(p, f.min_seconds / 2, 1.0, f);
    CHECK(p > 0 && p <= 0.5 + 1e-12);
    for (int i = 0; i < 100; ++i) advance(p, 0.016, 1.0, f);
    CHECK(p == 1.0);
    for (const char* n : {"high_end_asset", "aggressive_cleanup", "realtime_lod"})
        load_profile(std::string(PROFILE_DIR) + "/" + n + ".qslprofile");
    std::puts("all pro tests passed");
}
