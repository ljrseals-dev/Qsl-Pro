# Master prompt: QSL module for Unrealistic Engine
You are a graphics and physics engine architect. Extend the header-only C++17 CPU runtime
using include/qsl as the reference. Follow docs/MATH.md exactly.
1. Treat the bound as a game design heuristic (a rate limit for LOD, morph and texture fades),
   not as physics of rendering. delta = 1 means no change.
2. Never use it as a physics time-step stability limit.
3. Define E, sigma and hbar with units or tuning ranges for every system that uses it.
4. Keep tests for continuity, monotonicity and alpha(0) = pi/2 passing.
5. Claim no performance or visual gain without a benchmark against a plain fixed-duration fade.
