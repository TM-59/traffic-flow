# Theory handbook

Why the models are correct, from the repository alone: every law and formula the code relies on, each stated in Markdown **with a figure**, its assumptions, a derivation outline or a reference, the place in the code that implements it, and the test that checks it numerically within a stated tolerance.

- Conventions: traffic units; $x$ is the position along a road in km, increasing in the direction of travel, $t$ the time in h, $k(x, t)$ the density in vehicles per km, $q$ the flow in vehicles per h and $v = q / k$ the speed in km/h. "Upstream" is smaller $x$. The test road has a free-flow speed $v_f = 100$ km/h and a jam density $k_j = 120$ veh/km.
- The reference values are the closed forms of the LWR theory, written out in the tests independently of `src/lwr.c`.
- Figures and the numbers quoted in the text are produced by the code itself: `make theory-figs` rewrites [figures/](figures/) and [figures/values.md](figures/values.md).
- `make theory-check` fails when a statement has no figure, a link or figure is broken, a legend covers data, a referenced function or test no longer exists, or a public function is missing from the tables below.

## Pages

1. [The LWR traffic flow model](01-lwr.md) — the Greenshields fundamental diagram, shock waves at the back of a queue and the fan of a queue discharging at a green light
2. [Car following: the intelligent driver model](02-car-following.md) — the gap at which cars of equal speed follow each other, and how a small deviation from it decays
3. [Signal timing and Webster's cycle length](03-signal-timing.md) — the delay of even arrivals at a red light, and the cycle length of least delay
4. [Open-channel flow and Manning's equation](04-open-channel.md) — the depth at which friction balances the slope, and how far a dam is felt upstream
5. [The hydraulic jump](05-hydraulic-jump.md) — how deep the water is behind a jump, and how much energy the jump destroys
6. [Flood routing by the Muskingum method](06-flood-routing.md) — how much lower and later a flood arrives downstream

## How the pieces depend on each other

```mermaid
flowchart TD
    S01["S01 Greenshields: q = vf k (1 - k/kj), capacity vf kj / 4 at kj / 2"] --> S02["S02 shock speed: s = (q2 - q1) / (k2 - k1)"]
    S01 --> S03["S03 rarefaction fan: k = (kj/2)(1 - x/(vf t))"]
    S01 --> S04["S04 car following: equilibrium gap (s0 + vT) / sqrt(1 - (v / v0)^delta)"]
    S04 --> S05["S05 small deviations decay at two rates"]
    S03 --> S06["S06 uniform delay C (1 - g/C)^2 / (2 (1 - q/s))"]
    S06 --> S07["S07 Webster: least delay near C0 = (1.5 L + 5) / (1 - Y)"]
    S08["S08 Manning: one normal depth for every flow"] --> S09["S09 backwater: dy/dx = (S - Sf) / (1 - Fr^2)"]
    S10["S10 Belanger: y2 / y1 = (sqrt(1 + 8 Fr^2) - 1) / 2"] --> S11["S11 energy lost: (y2 - y1)^3 / (4 y1 y2)"]
    S09 -.->|"ends where Fr reaches 1"| S10
    S12["S12 storage K (x I + (1 - x) O): peak of the routed flood"] --> S13["S13 sine inflow: reduced by g(omega)"]
```

## Coverage: statement → page → figure → code → test

| ID | Statement | Page | Figure | Code | Test |
|---|---|---|---|---|---|
| S01 | With the Greenshields relation $v = v_f (1 - k / k_j)$ the flow is $q(k) = v_f k (1 - k / k_j)$, zero at $k = 0$ and $k = k_j$, with the capacity $q_\text{max} = v_f k_j / 4$ at the critical density $k_c = k_j / 2$; a disturbance travels at the wave speed $q'(k) = v_f (1 - 2k / k_j)$; a uniform road stays uniform and carries $q(k)$ | [1](01-lwr.md) | `figures/fundamental.svg` | `src/lwr.c#greenshields_flow`, `src/lwr.c#greenshields_wave` | `tests/test_lwr.c#test_fundamental_diagram` |
| S02 | Where a lighter upstream density $k_1$ meets a heavier downstream density $k_2 > k_1$, the density jumps at a shock that moves at $s = (q_2 - q_1) / (k_2 - k_1)$, which for Greenshields is $v_f (1 - (k_1 + k_2) / k_j)$; the number of vehicles changes only by what crosses the ends of the road | [1](01-lwr.md) | `figures/shock.svg` | `src/lwr.c#lwr_godunov`, `src/lwr.c#godunov_flux` | `tests/test_lwr.c#test_shock_speed`, `tests/test_lwr.c#test_rejects_bad_input` |
| S03 | Where a heavier upstream density meets a lighter downstream one, the density spreads in a fan of characteristics; for a queue at jam density released at $x_0$ at $t = 0$ (a light turning green), $k = (k_j / 2)(1 - (x - x_0) / (v_f t))$ for $\lvert x - x_0 \rvert < v_f t$, and no shock forms | [1](01-lwr.md) | `figures/fan.svg` | `src/lwr.c#lwr_godunov`, `src/lwr.c#godunov_flux` | `tests/test_lwr.c#test_rarefaction_fan` |
| S04 | $\dot v = a[1 - (v / v_0)^\delta - (s^* / s)^2]$ settles behind a leader of constant speed at the gap $s_e = (s_0 + vT) / \sqrt{1 - (v / v_0)^\delta}$ | [2](02-car-following.md) | `figures/idm-gaps.svg` | `src/idm.c#idm_acceleration`, `src/idm.c#idm_equilibrium_gap`, `src/idm.c#idm_platoon` | `tests/test_idm.c#test_idm_acceleration`, `tests/test_idm.c#test_idm_reaches_equilibrium` |
| S05 | A small deviation of the gap obeys $\ddot y + g \dot y + w y = 0$ with $g, w > 0$ from the partial derivatives of the acceleration | [2](02-car-following.md) | `figures/idm-decay.svg` | `src/idm.c#idm_decay` | `tests/test_idm.c#test_idm_decay` |
| S06 | Even arrivals of flow $q$ at a signal of cycle $C$, green $g$ and saturation flow $s$ are delayed by $C (1 - g / C)^2 / (2 (1 - q / s))$ on average when the green clears the queue | [3](03-signal-timing.md) | `figures/signal-delay.svg` | `src/signal.c#uniform_delay`, `src/signal.c#signal_delay` | `tests/test_signal.c#test_uniform_delay`, `tests/test_signal.c#test_always_green` |
| S07 | The delay of random arrivals is least near $C_0 = (1.5 L + 5) / (1 - Y)$, and flat around it | [3](03-signal-timing.md) | `figures/webster.svg` | `src/signal.c#webster_cycle`, `src/signal.c#signal_delay` | `tests/test_signal.c#test_webster_cycle` |
| S08 | Uniform flow carries $Q = \frac{1}{n} A (A/P)^{2/3} \sqrt S$, which fixes one normal depth | [4](04-open-channel.md) | `figures/channel-depth.svg` | `src/channel.c#manning_flow`, `src/channel.c#normal_depth` | `tests/test_channel.c#test_normal_depth` |
| S09 | The depth follows $dy/dx = (S - S_f) / (1 - \mathrm{Fr}^2)$ and decays to the normal one over the length $\ell$ upstream | [4](04-open-channel.md) | `figures/backwater.svg` | `src/channel.c#depth_upstream`, `src/channel.c#froude_number` | `tests/test_channel.c#test_backwater_decay`, `tests/test_channel.c#test_backwater_distance` |
| S10 | Behind a jump $y_2 / y_1 = \frac{1}{2} (\sqrt{1 + 8\, \mathrm{Fr}_1^2} - 1)$ | [5](05-hydraulic-jump.md) | `figures/jump-momentum.svg` | `src/jump.c#conjugate_depth`, `src/jump.c#momentum_function`, `src/jump.c#belanger_ratio` | `tests/test_jump.c#test_conjugate_depth` |
| S11 | The jump loses the specific energy $(y_2 - y_1)^3 / (4 y_1 y_2)$ | [5](05-hydraulic-jump.md) | `figures/jump-loss.svg` | `src/jump.c#specific_energy` | `tests/test_jump.c#test_energy_loss` |
| S12 | A reach that stores $K [x I + (1 - x) O]$ passes a flood on by a three-term recursion; its peak follows from an exact solution | [6](06-flood-routing.md) | `figures/flood-routing.svg` | `src/muskingum.c#muskingum_coefficients`, `src/muskingum.c#muskingum_route`, `src/muskingum.c#muskingum_storage` | `tests/test_muskingum.c#test_peak_attenuation`, `tests/test_muskingum.c#test_volume` |
| S13 | A periodic inflow is reduced by $\sqrt{(1 + (Kx\omega)^2) / (1 + (K(1 - x)\omega)^2)}$ | [6](06-flood-routing.md) | `figures/flood-gain.svg` | `src/muskingum.c#muskingum_gain` | `tests/test_muskingum.c#test_sine_gain` |

## Checks and tolerances

The road is 20 km long and divided into $n$ equal cells; the simulation steps with a Courant number of 0.9, $\Delta t = 0.9\, \Delta x / v_f$ (shortened so that each call ends exactly at its time). Every simulation starts from outputs filled with NaN, a value that is not a number counts as a failure, and the largest error over a set of values keeps a NaN.

| Test | What is compared | Tolerance |
|---|---|---|
| `test_fundamental_diagram` | `greenshields_flow` against $v_f k (1 - k / k_j)$ written out in the test at 1201 densities from 0 to $k_j$; the largest flow over 12001 densities against $v_f k_j / 4$ and its density against $k_j / 2$; `greenshields_wave` against a central difference of the written-out flow at the same 1201 densities; uniform roads at 15, 60 and 100 veh/km on 200 cells for 0.1 h: every cell against the initial density and the vehicles entering and leaving against $q(k)\, t$; all 3 solved | 10⁻¹² relative; 10⁻¹² relative and within one grid step; 10⁻⁶ of $v_f$; 10⁻¹² relative |
| `test_shock_speed` | three shocks starting at 10 km (20 → 60, 30 → 110 and 50 → 100 veh/km, speeds 33.333, −16.667 and −25 km/h) on 400, 800 and 1600 cells: the speed fitted by least squares to the position where $k$ crosses $(k_1 + k_2) / 2$ at 91 times from 0.02 h to 0.2 h, against $(q_2 - q_1) / (k_2 - k_1)$; that position against $x_0 + s t$ (with $x_0$ = 10 km) at every time; the vehicles on the road against the initial count plus those entering minus those leaving; all 91 crossings found on all 9 runs | 1 % relative (the Issue's bound); 3 cells; 10⁻¹⁰ relative |
| `test_rarefaction_fan` | a queue at jam density on the first 10 km of an empty road, released at $t = 0$, on 400, 800 and 1600 cells at 0.08 h: the $L^1$ difference from the fan $k = (k_j / 2)(1 - (x - 10) / (v_f t))$ over the road, divided by $k_j \cdot 2 v_f t$ (the density jump times the fan width); the change of that error with refinement; the vehicle count; all 3 solved | 1 %; strictly shrinking; 10⁻¹² relative |
| `test_rejects_bad_input` | `lwr_godunov` with no cell, a zero cell length, a negative time, a Courant number of 0 and of 1.5, a zero free-flow speed, a NaN jam density, a density below 0 and above $k_j$ in one cell and no density array returns $-1$ (10 bad calls), while a good run is solved | exact |

The 1 % bound on the shock speed is the one set in the Issue. The fitted speed is an average over a shock that travels between 3.0 and 6.0 km during the fitted times, that is between 60 and 480 cells; the shock profile of a first-order scheme spreads over a few cells but keeps its shape, so its crossing position moves at the shock speed up to a bounded offset, and a fit over this distance is expected to be far inside 1 %. A frozen step, the result of a scheme that admits a stationary expansion shock, would leave an $L^1$ difference of 25 % in the fan test, far outside its 1 % bound.
| `test_idm_acceleration` | 10000 random drivers and situations: the acceleration against the formula; the acceleration at the equilibrium gap against 0 | 10⁻¹² relative |
| `test_idm_reaches_equilibrium` | ten cars from random gaps and speeds behind a leader at 2, 10, 20, 25, 30 m/s, 4000 s in steps of 0.05 s: gaps and speeds against $s_e$ and the speed of the leader | 10⁻⁶ m; 10⁻⁶ m/s |
| `test_idm_decay` | 1, 5, 15, 30 m/s: the rates against $w$ and a central difference of the acceleration; a deviation of 1 mm against the linear solution at 60 times | 10⁻⁷ relative; 10⁻³ of its start |
| `test_idm_refuses` | bad drivers, gaps, speeds and steps return NaN or $-1$ | exact |
| `test_uniform_delay` | 200 random signals over 50 cycles of even arrivals: `uniform_delay` against $r^2 / (2C(1 - q/s))$; the simulated mean delay against it | 10⁻¹² relative; 0.05 s |
| `test_always_green` | random arrivals, no red, $x = 0.3, 0.6, 0.8$, 4 × 10⁶ vehicles: the mean delay against the M/D/1 wait $x / (2s(1 - x))$ | 2 % |
| `test_webster_cycle` | five intersections, cycles from $C_0 / 2$ to $2 C_0$ in steps of $C_0 / 20$, 200000 vehicles per approach: the cycle of least delay; the delay at $C_0$ over the least; `webster_cycle` against the formula | $0.6\,C_0$ to $1.5\,C_0$; at most 10 % more; 10⁻¹² relative |
| `test_signal_refuses` | greens, flows, cycles and counts outside their range return NaN | exact |
| `test_normal_depth` | 500 random channels: the flow at the computed depth against the given one; 500 triangular and 500 very wide ones against their closed forms | 10⁻¹² relative; 10⁻⁵ for the wide ones |
| `test_backwater_decay` | random channels with $\mathrm{Fr} < 0.8$: the decay of a difference of $10^{-6} y_n$ over $\ell$ against $1/e$ | 10⁻⁴ relative; at least 200 channels |
| `test_backwater_distance` | two dams: the integral of $(1 - \mathrm{Fr}^2) / (S - S_f)$ between the depths at 0 and 3 km against 3 km | 10⁻⁶ relative |
| `test_channel_refuses` | channels without width, slope or roughness, no flow, supercritical flow return NaN | exact |
| `test_conjugate_depth` | 1000 jumps, Froude numbers 1.1 to 20: the root of the momentum function against the equation; the force on the water against its change of momentum; the conjugate of the conjugate | 10⁻¹² relative; 10⁻¹¹ |
| `test_energy_loss` | the same: the difference of the specific energies against $(y_2 - y_1)^3 / (4 y_1 y_2)$, and its sign; $\mathrm{Fr} = 3$ by hand | 10⁻¹² of $E_1$; rounding |
| `test_jump_refuses` | no flow or depth returns NaN; no jump at the critical depth | exact; 10⁻⁶ |
| `test_peak_attenuation` | five floods and reaches: the attenuation of the peak against the exact solution; the error at $\Delta t = 0.1$ h over that at 0.05 h | 10⁻³ relative; $4 \pm 0.1$ |
| `test_volume` | 200 random inflows of 200 steps: the change of storage against inflow minus outflow; the sum of the coefficients | 10⁻¹² of the volume; 10⁻¹⁴ |
| `test_sine_gain` | 100 random reaches: the amplitude of the routed sine against the frequency response of the recursion; `muskingum_gain`; no reduction for $x = 1/2$ | 10⁻¹⁰; 10⁻¹⁴ |
| `test_muskingum_refuses` | travel times, weights and steps outside their range; the signs of the coefficients | exact |

## Public functions that state no law

These are plumbing; they appear here so that the check can tell "not a law" from "forgotten".

| Function | What it is |
|---|---|
| `src/svg.c#svg_plot` | writes the line and point charts of this handbook (`make theory-figs`) |
