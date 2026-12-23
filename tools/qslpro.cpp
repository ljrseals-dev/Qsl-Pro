// qslpro mesh  in.obj out.obj profile
// qslpro image in.pfm out.pfm profile
#include <qsl/pro/profile.hpp>
#include <cstdio>
#include <cstring>
#include <sstream>

using namespace qsl::pro;

static Mesh read_obj(const char* path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("cannot open input");
    Mesh m; std::string line;
    while (std::getline(in, line)) {
        std::istringstream ss(line); std::string tag; ss >> tag;
        if (tag == "v") { Vec3 v; if (!(ss >> v.x >> v.y >> v.z)) throw std::runtime_error("bad vertex"); m.v.push_back(v); }
        else if (tag == "f") {
            std::vector<std::size_t> ids; std::string w;
            while (ss >> w) {
                const long i = std::stol(w);
                if (i == 0 || (i < 0 && std::size_t(-i) > m.v.size())) throw std::runtime_error("bad face");
                ids.push_back(i > 0 ? std::size_t(i - 1) : m.v.size() - std::size_t(-i));
            }
            if (ids.size() != 3) throw std::runtime_error("triangulate the mesh first");
            m.f.push_back({ids[0], ids[1], ids[2]});
        }
    }
    return m;
}

// Writes positions and faces only; the Blender add-on copies positions back.
static void write_obj(const char* path, const Mesh& m) {
    std::ofstream out(path);
    out.precision(10);
    for (const auto& v : m.v) out << "v " << v.x << ' ' << v.y << ' ' << v.z << '\n';
    for (const auto& t : m.f) out << "f " << t.a + 1 << ' ' << t.b + 1 << ' ' << t.c + 1 << '\n';
    if (!out) throw std::runtime_error("write failed");
}

// Little-endian RGB PFM. Row order is preserved.
static Image read_pfm(const char* path) {
    std::ifstream in(path, std::ios::binary);
    std::string magic; Image im; double scale = 0;
    if (!(in >> magic >> im.w >> im.h >> scale) || magic != "PF" || scale >= 0 ||
        im.w <= 0 || im.h <= 0 || im.w > 16384 || im.h > 16384)
        throw std::runtime_error("need a little-endian RGB PFM up to 16384 px");
    in.get();
    im.rgb.resize(std::size_t(im.w) * im.h * 3);
    if (!in.read(reinterpret_cast<char*>(im.rgb.data()), std::streamsize(im.rgb.size() * sizeof(float))))
        throw std::runtime_error("truncated PFM");
    for (float v : im.rgb) if (!std::isfinite(v)) throw std::runtime_error("non-finite pixel");
    return im;
}

int main(int argc, char** argv) {
    if (argc != 5) { std::puts("usage: qslpro mesh|image input output profile"); return 2; }
    try {
        const Profile p = load_profile(argv[4]);
        if (!std::strcmp(argv[1], "mesh")) {
            Mesh m = read_obj(argv[2]);
            denoise(m, p.surface);
            write_obj(argv[3], m);
        } else if (!std::strcmp(argv[1], "image")) {
            Image im = read_pfm(argv[2]);
            develop(im, p.develop);
            std::ofstream out(argv[3], std::ios::binary);
            out << "PF\n" << im.w << ' ' << im.h << "\n-1.0\n";
            out.write(reinterpret_cast<const char*>(im.rgb.data()), std::streamsize(im.rgb.size() * sizeof(float)));
            if (!out) throw std::runtime_error("write failed");
        } else throw std::runtime_error("unknown mode");
    } catch (const std::exception& e) { std::fprintf(stderr, "qslpro: %s\n", e.what()); return 1; }
}
