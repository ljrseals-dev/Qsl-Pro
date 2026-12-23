// Writes (alpha, p_star) pairs for the shader, indexed by x = sqrt(1-delta).
#include <qsl/qsl.hpp>
#include <cstdio>

int main() {
    const int n = 1024;
    std::puts("index,alpha,p_star");
    for (int i = 0; i < n; ++i) {
        const double x = double(i) / (n - 1);
        const auto s = qsl::saturation(1.0 - x * x);
        std::printf("%d,%.9g,%.9g\n", i, s.alpha, s.p_star);
    }
}
