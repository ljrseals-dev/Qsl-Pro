// Game-side use: rate-limit an LOD/morph/texture cross-fade.
// This is a design heuristic borrowed from the physics, not a physical law of rendering.
#pragma once
#include "qsl.hpp"

namespace qsl {

struct Transition {
    double progress = 0.0;  // 0..1

    // change: how different the target is, 0..1 (delta = 1 - change).
    double advance(double dt, double change, double energy, double sigma, double hbar) {
        const double tau = min_time(energy, sigma, 1.0 - change, hbar);
        const double step = tau > 0.0 ? std::max(dt, 0.0) / tau : 1.0;
        progress = std::min(1.0, progress + step);
        return progress;
    }
};

}  // namespace qsl
