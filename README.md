# traffic-flow

Civil and traffic engineering in C11: traffic flow, open-channel hydraulics and structural loads on simple frames, each checked against theory.

Plain C11 with only `libm`. Every law, formula or theorem the code relies on is stated in the theory handbook ([docs/theory](docs/theory/README.md)) with a figure, the function that implements it and the test that checks it numerically.

## Models

### The LWR traffic flow model

Vehicles are conserved, and the flow depends on the local density: with the Greenshields relation $q = v_f k (1 - k / k_j)$ the road carries at most $v_f k_j / 4$ vehicles per hour, at half the jam density. Where light traffic runs into dense traffic the density jumps at a shock that moves at $s = (q_2 - q_1) / (k_2 - k_1)$, backwards at the end of a growing queue; where a queue is released it spreads out in a fan. `lwr_godunov` solves the conservation law with the Godunov scheme (the cell transmission model: the flux between two cells is the smaller of the upstream demand and the downstream supply, `godunov_flux`), and the tests compare it with the fundamental diagram, the shock speed and the fan ([src/lwr.c](src/lwr.c), theory in [docs/theory/01-lwr.md](docs/theory/01-lwr.md)).

![Shock position against time](docs/theory/figures/shock.svg)

![A queue released at a green light, 0.08 h later](docs/theory/figures/fan.svg)

What `make test` compares with theory (measured on the current code; $v_f$ = 100 km/h, $k_j$ = 120 veh/km, a 20 km road):

| Check | Measured | Theory | Tolerance |
|---|---|---|---|
| Fundamental diagram at 1201 densities; capacity | exact; 3000 veh/h at 60 veh/km | $v_f k (1 - k / k_j)$; $v_f k_j / 4$ at $k_j / 2$ | 10⁻¹² |
| Wave speed | within 6.6 × 10⁻¹² of $v_f$ | $v_f (1 - 2k / k_j)$ | 10⁻⁶ of $v_f$ |
| Uniform roads at 15, 60, 100 veh/km | stay uniform; flow through both ends within 1.6 × 10⁻¹⁵ | $q(k)$ | 10⁻¹² |
| Shock speed, 20 → 60, 30 → 110, 50 → 100 veh/km on 400, 800, 1600 cells | 33.33321, −16.66715, −25.00002 km/h on 400 cells; at most 2.9 × 10⁻⁵ relative off | $(q_2 - q_1) / (k_2 - k_1)$ = 33.33333, −16.66667, −25 km/h | 1 % |
| Shock position | within 0.084 cells | $x_0 + s t$ | 3 cells |
| Vehicles conserved | to 7.1 × 10⁻¹⁶ (shocks), 1.3 × 10⁻¹⁵ (fan) | initial count + entering − leaving | 10⁻¹⁰, 10⁻¹² |
| Queue released at a green light: $L^1$ difference from the fan | 4.1 × 10⁻³, 2.3 × 10⁻³, 1.3 × 10⁻³ on 400, 800, 1600 cells | $(k_j / 2)(1 - (x - x_0) / (v_f t))$ | 1 %, shrinking |
| Bad input | 10 of 10 refused, 1 of 1 good run solved | refused | exact |

### Car following

In the intelligent driver model every car looks at the one in front and accelerates or brakes. Behind a leader of constant speed $v$ it settles at the gap $(s_0 + vT) / \sqrt{1 - (v / v_0)^\delta}$, and a small deviation from it decays at two rates that follow from the same equation. `idm_platoon` integrates the cars ([src/idm.c](src/idm.c), theory in [docs/theory/02-car-following.md](docs/theory/02-car-following.md)): ten cars with random gaps end within 1.7 × 10⁻¹¹ m of the closed form at five speeds (tolerance 10⁻⁶ m), and small deviations follow the linear theory within 8.9 × 10⁻⁵ of their start (tolerance 10⁻³).

![Gaps of five cars settling at the equilibrium gap](docs/theory/figures/idm-gaps.svg)

### Signal timing

A red light delays even arrivals by $C (1 - g/C)^2 / (2 (1 - q/s))$ on average; random arrivals wait longer, the more so the closer the signal is to its capacity. Short cycles lose capacity and long ones make long reds, and Webster's formula $C_0 = (1.5L + 5) / (1 - Y)$ gives the cycle in between. `signal_delay` sends vehicles one by one through the signal ([src/signal.c](src/signal.c), theory in [docs/theory/03-signal-timing.md](docs/theory/03-signal-timing.md)): at five intersections the least delay lies at 0.95 to 1.05 $C_0$, and the delay at $C_0$ is at most 1.5 % above it.

![Delay of an intersection against the cycle length](docs/theory/figures/webster.svg)

### Open-channel flow

A river runs at the depth where friction balances the slope. `normal_depth` solves Manning's equation $Q = \frac{1}{n} A (A/P)^{2/3} \sqrt S$ for that depth, and `depth_upstream` follows the water surface behind a dam back to it ([src/channel.c](src/channel.c), theory in [docs/theory/04-open-channel.md](docs/theory/04-open-channel.md)). The computed depths return the flow within 2 × 10⁻¹⁵ for 500 random channels and match the closed form of triangular ones.

![Depth behind a dam](docs/theory/figures/backwater.svg)

### Hydraulic jump

Fast shallow water turns into slow deep water in a jump. `conjugate_depth` finds the depth behind it from the balance of momentum alone ([src/jump.c](src/jump.c), theory in [docs/theory/05-hydraulic-jump.md](docs/theory/05-hydraulic-jump.md)); for 1000 jumps it agrees with the Bélanger equation $y_2/y_1 = \frac{1}{2}(\sqrt{1 + 8\,\mathrm{Fr}^2} - 1)$ within 2 × 10⁻¹⁵, and the lost energy with $(y_2 - y_1)^3 / (4 y_1 y_2)$. At a Froude number of 5.5 the jump destroys 53 % of the specific energy.

![Energy lost in a hydraulic jump](docs/theory/figures/jump-loss.svg)

### Flood routing

A flood arrives lower and later at the end of a river reach. `muskingum_route` computes the outflow from two numbers, the travel time $K$ and a weight $x$ ([src/muskingum.c](src/muskingum.c), theory in [docs/theory/06-flood-routing.md](docs/theory/06-flood-routing.md)). For five reaches the reduction of the peak agrees with the exact solution of the storage equation within 2 × 10⁻⁵, and for sine-shaped inflows the amplitude with the frequency response of the method within 3 × 10⁻¹⁴.

![Inflow and outflow of a flood](docs/theory/figures/flood-routing.svg)

## Running

```sh
make               # build the tests and the figure generator
make test          # the models against theory (a few seconds)
make check         # build, tests and the theory handbook check
make theory-figs   # regenerate docs/theory/figures and values.md
make theory-check  # docs/theory against the code
```

Needs a C11 compiler and `make`; the handbook check needs Python 3 (standard library only).

## Planned models

Civil and traffic engineering: Bearing capacity of shallow foundations, Earth pressure on retaining walls, Moment distribution for continuous beams.

## License

MIT, see [LICENSE](LICENSE).
