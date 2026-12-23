// One profile = develop (Lightroom-style) + surface (Blender-side) + fade (original QSL).
#pragma once
#include "../transition.hpp"
#include "develop.hpp"
#include "surface.hpp"
#include <fstream>
#include <map>
#include <string>

namespace qsl::pro {

struct FadeSettings { double energy = 2, sigma = 3, hbar = 0.5, min_seconds = 0.1, max_seconds = 0.6; };

struct Profile { DevelopSettings develop; SurfaceSettings surface; FadeSettings fade; };

// QSL sets the duration; min/max keep it usable on screen. Returns progress 0..1.
inline double advance(double& progress, double dt, double change, const FadeSettings& f) {
    if (f.min_seconds > f.max_seconds) throw std::invalid_argument("min_seconds > max_seconds");
    const double t = std::clamp(min_time(f.energy, f.sigma, 1 - std::clamp(change, 0.0, 1.0), f.hbar),
                                f.min_seconds, f.max_seconds);
    progress = t > 0 ? std::min(1.0, progress + std::max(dt, 0.0) / t) : 1.0;
    return progress;
}

inline std::map<std::string, double*> fields(Profile& p) {
    auto& d = p.develop; auto& f = p.fade;
    return {{"exposure", &d.exposure}, {"contrast", &d.contrast}, {"highlights", &d.highlights},
            {"shadows", &d.shadows}, {"whites", &d.whites}, {"blacks", &d.blacks},
            {"temperature", &d.temperature}, {"tint", &d.tint}, {"texture", &d.texture},
            {"clarity", &d.clarity}, {"vibrance", &d.vibrance}, {"saturation", &d.saturation},
            {"amount", &d.amount}, {"sigma_range", &p.surface.sigma_range}, {"energy", &f.energy},
            {"sigma", &f.sigma}, {"hbar", &f.hbar}, {"min_seconds", &f.min_seconds},
            {"max_seconds", &f.max_seconds}};
}

// key=value lines; '#' starts a comment. Unknown keys are errors.
inline Profile load_profile(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("cannot open profile " + path);
    Profile p; auto table = fields(p); std::string line;
    while (std::getline(in, line)) {
        line = line.substr(0, line.find('#'));
        if (line.find_first_not_of(" \t\r") == std::string::npos) continue;
        const auto eq = line.find('=');
        if (eq == std::string::npos) throw std::runtime_error("bad line: " + line);
        std::string key = line.substr(0, eq);
        key.erase(std::remove_if(key.begin(), key.end(), [](unsigned char ch) { return std::isspace(ch); }), key.end());
        const double value = std::stod(line.substr(eq + 1));
        if (!std::isfinite(value)) throw std::runtime_error("non-finite value: " + key);
        if (key == "normal_iterations") p.surface.normal_iterations = int(std::clamp(value, 0.0, 100.0));
        else if (key == "vertex_iterations") p.surface.vertex_iterations = int(std::clamp(value, 0.0, 200.0));
        else if (table.count(key)) *table[key] = value;
        else throw std::runtime_error("unknown key: " + key);
    }
    return p;
}

}  // namespace qsl::pro
