#include <qsl/transition.hpp>
#include <cstdio>

int main() {
    qsl::Transition fade;
    for (int frame = 1; fade.progress < 1.0 && frame < 600; ++frame) {
        const double p = fade.advance(1.0 / 60, 0.6, 2.0, 3.0, 0.5);
        std::printf("frame %2d  blend %.3f\n", frame, p);
    }
}
