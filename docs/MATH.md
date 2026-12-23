# The bound
E*tau/hbar >= T(delta, r), r = sigma/E.

* r <= 1: T = arccos(sqrt(delta))/r
* 1 < r < r*: T = 2/(1+r^2) * asin((1+r^2)/(2r) * sqrt(1-delta))
* r >= r*: T = alpha(delta)

With p = 1/(1+r^2), the middle branch is the two-level time
f(p) = 2p asin( sqrt((1-delta)/(4p(1-p))) ).
alpha(delta) = min f(p), and r* = sqrt((1-p*)/p*). The slope is zero at the minimum, so the join is C1.

## Corrections to the source draft
* alpha(delta) is not (2/pi) arccos(sqrt(delta)). At delta = 0 it must be pi/2, not 1.
* r* comes from the minimisation above, not the draft's bisection or shader approximation.
* The bound is a minimum DURATION. It is not a stability clamp for physics time steps,
  which need an upper limit (e.g. CFL).
