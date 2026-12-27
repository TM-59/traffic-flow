# 2. Car following: the intelligent driver model

Seen from a bridge, traffic is a density and a flow; seen from the driver's seat it is one car in front and a pedal. The intelligent driver model turns the second view into one equation per car and gives back the first: cars at equal speed keep a gap that depends on the speed only, and that gap is a fundamental diagram. The measured numbers quoted here are printed by `make test` or taken from [figures/values.md](figures/values.md), which `make theory-figs` regenerates.

The parameters used on this page are $v_0 = 120$ km/h, $T = 1.6$ s, $s_0 = 2$ m, $a = 0.73$ m/s², $b = 1.67$ m/s² and $\delta = 4$, the typical values of Table I of the paper cited below.

## S04 — The equilibrium gap

**Statement.** A car at speed $v$ with the gap $s$ to the car in front, which it approaches at $\Delta v$, accelerates at

$$\dot v = a\left[1 - \Bigl(\frac{v}{v_0}\Bigr)^{\delta} - \Bigl(\frac{s^*}{s}\Bigr)^2\right], \qquad s^* = s_0 + vT + \frac{v\,\Delta v}{2\sqrt{ab}}.$$

Behind a car of constant speed $v < v_0$ it settles at the same speed and the gap

$$s_e(v) = \frac{s_0 + vT}{\sqrt{1 - (v / v_0)^{\delta}}}.$$

![Gaps of five cars settling at the equilibrium gap](figures/idm-gaps.svg)

*Figure: the gaps of the first five of ten cars that start with different gaps behind a leader at 20 m/s, from `idm_platoon`, and the equilibrium gap (grey line).*

**Assumptions and where they break.** One lane, identical drivers who react without delay and look at one car only. At $v = v_0$ there is no equilibrium gap: a car at its desired speed falls behind any leader as fast as itself. Behind a leader whose speed varies, small disturbances can grow from car to car and become stop-and-go waves; a constant leader, as here, lets every car settle in the end.

**Derivation outline.** With $\Delta v = 0$ the bracket vanishes when $(s^* / s)^2 = 1 - (v / v_0)^\delta$ with $s^* = s_0 + vT$. That the car goes there follows from S05: small deviations decay. Treiber, Hennecke and Helbing, *Congested traffic states in empirical observations and microscopic simulations* (arXiv:cond-mat/0002177), equations (6) to (8).

**Code.** `idm_acceleration` and `idm_equilibrium_gap` in `src/idm.c`; `idm_platoon` integrates any number of cars behind a leader of constant speed by the classical fourth-order Runge–Kutta method.

**Check.** `test_idm_acceleration`: 10000 random drivers and situations against the formula, and no acceleration at the equilibrium gap, to $1 \times 10^{-12}$ relative. `test_idm_reaches_equilibrium`: ten cars with random gaps and speeds behind a leader at 2, 10, 20, 25 or 30 m/s are at the closed-form gap within $1 \times 10^{-6}$ m and at its speed within $1 \times 10^{-6}$ m/s after 4000 s. Measured: within $1.7 \times 10^{-11}$ m of 5.200, 18.073, 36.443, 50.798 and 85.262 m. `test_idm_refuses`: bad input is refused.

## S05 — Small deviations decay at two rates

**Statement.** Behind a leader of constant speed $v$ a small deviation $y = s - s_e$ obeys $\ddot y + g\,\dot y + w\,y = 0$ with

$$w = \frac{2a\,(s_0 + vT)^2}{s_e^3}, \qquad g = a\left[\frac{\delta\, v^{\delta - 1}}{v_0^{\delta}} + \frac{2\,(s_0 + vT)\,T}{s_e^2}\right] + \frac{(s_0 + vT)\, v}{s_e^2} \sqrt{\frac{a}{b}},$$

so it is a combination of $e^{-r_1 t}$ and $e^{-r_2 t}$ with $r_{1,2} = g/2 \mp \sqrt{g^2/4 - w}$, or a decaying oscillation when $g^2 < 4w$. Both $g$ and $w$ are positive: the equilibrium is always stable for one car behind a steady leader.

![Decay of a small deviation of the gap](figures/idm-decay.svg)

*Figure: a deviation of 1 mm against time at 1, 5, 15 and 30 m/s, as a fraction of its start: linear theory (lines) and `idm_platoon` (dots).*

**Assumptions and where they break.** The deviation is small against the gap; large ones follow the full equation, in which braking is stronger than acceleration. Stability behind a steady leader does not mean that a long platoon damps disturbances.

**Derivation outline.** Write $\dot v = f(s, v, \Delta v)$. With $\dot y = -u$ for the excess speed $u$ and $\dot u = f_s\, y + (f_v + f_{\Delta v})\, u$, eliminating $u$ gives $w = f_s$ and $g = -(f_v + f_{\Delta v})$. The partial derivatives of the acceleration of S04 at $s = s_e$, $\Delta v = 0$ are the terms above, and the quadratic equation $r^2 - g r + w = 0$ gives the rates.

**Code.** `idm_decay` in `src/idm.c` returns the two rates, or the damping $g/2$ and the frequency.

**Check.** `test_idm_decay`: at 1, 5, 15 and 30 m/s the rates agree with $w$ and a central difference of the acceleration to $1 \times 10^{-7}$ relative, and the integrated deviation of 1 mm follows the linear solution within $1 \times 10^{-3}$ of its start at each of 60 seconds. Measured: damping 0.4163 and 0.2821 1/s with oscillation at 1 and 5 m/s, rates 0.2177 and 0.2422 1/s at 15 m/s, 0.0319 and 0.1844 1/s at 30 m/s; the deviation within $8.9 \times 10^{-5}$.
