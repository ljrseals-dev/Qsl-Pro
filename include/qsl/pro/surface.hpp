// Feature-preserving mesh denoising: bilateral face-normal filter, then vertex update.
// Only vertex positions change, so topology and UVs survive.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace qsl::pro {

struct Vec3 { double x = 0, y = 0, z = 0; };
inline Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 operator*(Vec3 a, double s) { return {a.x * s, a.y * s, a.z * s}; }
inline double dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(Vec3 a, Vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline double length(Vec3 a) { return std::sqrt(dot(a, a)); }
inline Vec3 unit(Vec3 a) { const double l = length(a); return l > 0 ? a * (1.0 / l) : Vec3{}; }

struct Tri { std::size_t a, b, c; };
struct Mesh { std::vector<Vec3> v; std::vector<Tri> f; };

struct SurfaceSettings {
    int normal_iterations = 5;   // 0 disables filtering
    int vertex_iterations = 10;
    double sigma_range = 0.35;   // smaller keeps sharper edges (distance between unit normals)
};

inline Vec3 face_normal(const Mesh& m, const Tri& t) {
    return unit(cross(m.v[t.b] - m.v[t.a], m.v[t.c] - m.v[t.a]));
}

inline void denoise(Mesh& m, const SurfaceSettings& s) {
    for (const auto& t : m.f)
        if (t.a >= m.v.size() || t.b >= m.v.size() || t.c >= m.v.size())
            throw std::out_of_range("face index out of range");
    if (!(s.sigma_range > 0)) throw std::invalid_argument("sigma_range must be > 0");
    if (s.normal_iterations <= 0 || m.f.empty()) return;

    std::vector<std::vector<std::size_t>> vf(m.v.size()), nb(m.f.size());
    for (std::size_t i = 0; i < m.f.size(); ++i)
        for (auto v : {m.f[i].a, m.f[i].b, m.f[i].c}) vf[v].push_back(i);
    for (std::size_t i = 0; i < m.f.size(); ++i) {
        for (auto v : {m.f[i].a, m.f[i].b, m.f[i].c}) nb[i].insert(nb[i].end(), vf[v].begin(), vf[v].end());
        std::sort(nb[i].begin(), nb[i].end());
        nb[i].erase(std::unique(nb[i].begin(), nb[i].end()), nb[i].end());
    }
    std::vector<Vec3> n(m.f.size()), c(m.f.size()), next(m.f.size());
    std::vector<double> area(m.f.size());
    double spacing = 0; std::size_t pairs = 0;
    for (std::size_t i = 0; i < m.f.size(); ++i) {
        const auto& t = m.f[i];
        n[i] = face_normal(m, t);
        area[i] = 0.5 * length(cross(m.v[t.b] - m.v[t.a], m.v[t.c] - m.v[t.a]));
        c[i] = (m.v[t.a] + m.v[t.b] + m.v[t.c]) * (1.0 / 3);
    }
    for (std::size_t i = 0; i < m.f.size(); ++i)
        for (auto j : nb[i]) if (j != i) { spacing += length(c[i] - c[j]); ++pairs; }
    const double ss = pairs ? spacing / pairs : 1.0;
    if (!(ss > 0)) return;

    for (int it = 0; it < s.normal_iterations; ++it) {
        for (std::size_t i = 0; i < m.f.size(); ++i) {
            Vec3 sum;
            for (auto j : nb[i]) {
                const double d = length(c[i] - c[j]) / ss, r = length(n[i] - n[j]) / s.sigma_range;
                sum = sum + n[j] * (area[j] * std::exp(-0.5 * (d * d + r * r)));
            }
            next[i] = length(sum) > 0 ? unit(sum) : n[i];
        }
        n.swap(next);
    }
    std::vector<Vec3> moved = m.v;
    for (int it = 0; it < s.vertex_iterations; ++it) {
        for (std::size_t v = 0; v < m.v.size(); ++v) {
            if (vf[v].empty()) continue;
            Vec3 d;
            for (auto i : vf[v]) {
                const auto& t = m.f[i];
                const Vec3 centre = (m.v[t.a] + m.v[t.b] + m.v[t.c]) * (1.0 / 3);
                d = d + n[i] * dot(n[i], centre - m.v[v]);
            }
            moved[v] = m.v[v] + d * (1.0 / vf[v].size());
        }
        m.v = moved;
    }
}

}  // namespace qsl::pro
