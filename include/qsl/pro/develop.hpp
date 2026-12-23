// Lightroom-style develop controls for colour/albedo images. Original maths, not Adobe's.
// Never run this on normal, roughness, metallic or height maps.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace qsl::pro {

struct Image { int w = 0, h = 0; std::vector<float> rgb; };  // sRGB-encoded, 0..1

struct DevelopSettings {
    double exposure = 0;  // stops
    // all others -100..100
    double contrast = 0, highlights = 0, shadows = 0, whites = 0, blacks = 0;
    double temperature = 0, tint = 0, texture = 0, clarity = 0, vibrance = 0, saturation = 0;
    double amount = 1;    // 0..2, scales every control
};

inline double to_linear(double v) { return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); }
inline double to_srgb(double v) { return v <= 0.0031308 ? v * 12.92 : 1.055 * std::pow(v, 1 / 2.4) - 0.055; }

namespace detail {
inline std::vector<double> box(const std::vector<double>& a, int w, int h, int r) {
    std::vector<double> sat(std::size_t(w + 1) * (h + 1), 0), out(a.size());
    auto S = [&](int x, int y) -> double& { return sat[std::size_t(y) * (w + 1) + x]; };
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
            S(x + 1, y + 1) = a[std::size_t(y) * w + x] + S(x, y + 1) + S(x + 1, y) - S(x, y);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const int x0 = std::max(0, x - r), x1 = std::min(w, x + r + 1);
            const int y0 = std::max(0, y - r), y1 = std::min(h, y + r + 1);
            out[std::size_t(y) * w + x] = (S(x1, y1) - S(x0, y1) - S(x1, y0) + S(x0, y0)) / double((x1 - x0) * (y1 - y0));
        }
    return out;
}
// Self-guided filter: edge-preserving base layer.
inline std::vector<double> guided(const std::vector<double>& p, int w, int h, int r, double eps) {
    std::vector<double> sq(p.size());
    for (std::size_t i = 0; i < p.size(); ++i) sq[i] = p[i] * p[i];
    auto mean = box(p, w, h, r), corr = box(sq, w, h, r);
    std::vector<double> a(p.size()), b(p.size());
    for (std::size_t i = 0; i < p.size(); ++i) {
        const double var = std::max(0.0, corr[i] - mean[i] * mean[i]);
        a[i] = var / (var + eps);
        b[i] = (1 - a[i]) * mean[i];
    }
    a = box(a, w, h, r); b = box(b, w, h, r);
    for (std::size_t i = 0; i < p.size(); ++i) a[i] = a[i] * p[i] + b[i];
    return a;
}
}  // namespace detail

inline void develop(Image& im, const DevelopSettings& s) {
    const std::size_t n = std::size_t(std::max(im.w, 0)) * std::max(im.h, 0);
    if (n == 0 || im.rgb.size() != n * 3) throw std::invalid_argument("bad image size");
    const double k = std::clamp(s.amount, 0.0, 2.0);
    auto u = [k](double v) { return k * std::clamp(v, -100.0, 100.0) / 100.0; };
    const double gain = std::pow(2.0, k * s.exposure);
    const double wb[3] = {std::pow(2.0, 0.3 * u(s.temperature) + 0.1 * u(s.tint)),
                          std::pow(2.0, -0.2 * u(s.tint)),
                          std::pow(2.0, -0.3 * u(s.temperature) + 0.1 * u(s.tint))};
    const double weight[3] = {0.2126, 0.7152, 0.0722};

    std::vector<double> lin(n * 3), lg(n);
    for (std::size_t i = 0; i < n; ++i) {
        double y = 0;
        for (int c = 0; c < 3; ++c) {
            lin[3 * i + c] = to_linear(std::clamp<double>(im.rgb[3 * i + c], 0, 1)) * gain * wb[c];
            y += weight[c] * lin[3 * i + c];
        }
        lg[i] = std::log2(y + 1e-4);
    }
    const int longest = std::max(im.w, im.h);  // radii scale with resolution
    const auto base = detail::guided(lg, im.w, im.h, std::max(2, longest / 40), 0.25);
    const auto fine = detail::guided(lg, im.w, im.h, std::max(1, longest / 400), 0.05);
    const double mid = std::log2(0.18);

    for (std::size_t i = 0; i < n; ++i) {
        const double t = std::clamp((base[i] - mid) / 2.5, -1.0, 1.0);
        double out = lg[i];
        out += u(s.contrast) * 0.4 * (base[i] - mid) * (1 - std::fabs(t));
        out += u(s.highlights) * std::max(t, 0.0);
        out += u(s.shadows) * std::max(-t, 0.0);
        out += u(s.clarity) * 0.5 * (fine[i] - base[i]);
        out += u(s.texture) * (lg[i] - fine[i]);
        const double scale = std::pow(2.0, out - lg[i]);
        double rgb[3], y = 0;
        for (int c = 0; c < 3; ++c) { rgb[c] = lin[3 * i + c] * scale; y += weight[c] * rgb[c]; }
        const double hi = std::max({rgb[0], rgb[1], rgb[2]}), lo = std::min({rgb[0], rgb[1], rgb[2]});
        const double chroma = hi > 0 ? (hi - lo) / hi : 0;
        const double sat = std::max(0.0, 1 + u(s.saturation) + u(s.vibrance) * (1 - chroma));
        for (int c = 0; c < 3; ++c) {
            double v = to_srgb(std::clamp(y + (rgb[c] - y) * sat, 0.0, 1.0));
            v += 0.15 * u(s.whites) * v * v + 0.15 * u(s.blacks) * (1 - v) * (1 - v);
            im.rgb[3 * i + c] = float(std::clamp(v, 0.0, 1.0));
        }
    }
}

}  // namespace qsl::pro
