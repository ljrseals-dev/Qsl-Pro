// QSL kernel: joint mean-energy / variance quantum speed limit, header-only C++17.
// Returns T(delta, r) such that E*tau/hbar >= T, with r = sigma/E.
// delta = overlap (fidelity) with the START state: 1 = no change, 0 = fully distinct.
#pragma once
#include <algorithm>
#include <cmath>
#include <limits>

namespace qsl {

constexpr double kPi = 3.14159265358979323846;

// Two-level bound at excited population p (0 < p <= 1/2), r^2 = (1-p)/p.
inline double two_level(double delta, double p) {
    const double a = std::sqrt((1.0 - delta) / (4.0 * p * (1.0 - p)));
    return 2.0 * p * std::asin(std::min(a, 1.0));
}

struct Saturation {
    double alpha;   // extended Margolus-Levitin floor
    double p_star;  // minimising population
    double r_star;  // dispersion ratio where the floor begins
};

// alpha(delta) = min over p of two_level(delta, p). Golden-section search.
inline Saturation saturation(double delta) {
    delta = std::clamp(delta, 0.0, 1.0);
    if (delta >= 1.0) return {0.0, 0.0, std::numeric_limits<double>::infinity()};
    double lo = 0.5 * (1.0 - delta) / (1.0 + std::sqrt(delta));  // (1-sqrt(delta))/2
    double hi = 0.5;
    const double g = 0.6180339887498949;
    for (int i = 0; i < 90; ++i) {
        const double a = hi - g * (hi - lo), b = lo + g * (hi - lo);
        if (two_level(delta, a) < two_level(delta, b)) hi = b; else lo = a;
    }
    const double p = 0.5 * (lo + hi);
    return {two_level(delta, p), p, std::sqrt((1.0 - p) / p)};
}

// Bound using a precomputed Saturation (one per delta).
inline double bound(double delta, double r, const Saturation& s) {
    delta = std::clamp(delta, 0.0, 1.0);
    if (delta >= 1.0) return 0.0;
    r = std::max(r, 1e-12);
    if (r <= 1.0) return std::acos(std::sqrt(delta)) / r;  // Mandelstam-Tamm
    if (r >= s.r_star) return s.alpha;                     // saturated
    return two_level(delta, 1.0 / (1.0 + r * r));          // dispersive
}

inline double bound(double delta, double r) { return bound(delta, r, saturation(delta)); }

// Minimum duration. energy = mean energy above ground (> 0), sigma = std deviation.
inline double min_time(double energy, double sigma, double delta, double hbar = 1.0) {
    if (!(energy > 0.0) || !(sigma > 0.0)) return std::numeric_limits<double>::infinity();
    return hbar / energy * bound(delta, sigma / energy);
}

}  // namespace qsl
