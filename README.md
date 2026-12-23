# QSL Kernel (Unrealistic Engine module)
Header-only C++17 implementation of the joint mean-energy/variance quantum speed limit,
used as a rate limiter for LOD, morph and texture cross-fades.

    cmake -S . -B build && cmake --build build && ctest --test-dir build

* `include/qsl/` core and transition helper
* `shaders/qsl.hlsl` GPU version (needs the table from `make_lut`; not yet compiled or tested)
* `docs/` math, corrections, master prompt

The physics use here is a heuristic. No performance or visual benefit has been measured.

## QSL-Pro (first version)
* Lightroom-style develop controls for colour images (own maths; LightCraft, which is Rust, was the feature reference)
* Bilateral-normal mesh denoising that moves vertices only
* Profiles in `profiles/`, CLI `qslpro`, Blender add-on `blender/qsl_pro_addon.py`

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build && ctest --test-dir build
    ./build/qslpro mesh in.obj out.obj profiles/high_end_asset.qslprofile

Limits: tested on a synthetic noisy cube only. The add-on has not been run in Blender.
No single-photo reconstruction, GPU path or LOD generation.
