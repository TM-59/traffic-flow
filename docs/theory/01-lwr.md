# 1. The LWR traffic flow model

Seen from a bridge, the traffic on a motorway behaves like a compressible fluid: where the density rises the cars slow down, and a jam at a bottleneck sends a wave backwards against the direction of travel. Lighthill and Whitham (1955) and Richards (1956) turned this picture into a model: vehicles are conserved, and the flow depends on the local density only. Two facts follow that every traffic engineer uses: the back of a queue moves at the speed of a shock, given by the flows and densities on either side, and a queue released at a green light spreads out in a fan whose front moves at the free-flow speed. The model solves the conservation law with the Godunov scheme (the cell transmission model of Daganzo) and compares the result with these closed forms. Every measured number quoted here is taken from [figures/values.md](figures/values.md), which `make theory-figs` regenerates.

## S01 — The Greenshields fundamental diagram: q = v_f k (1 − k/k_j)

**Statement.** Greenshields (1935) observed that the speed falls about linearly with the density, $v = v_f (1 - k / k_j)$, from the free-flow speed $v_f$ on an empty road to zero at the jam density $k_j$. The flow $q = k v$ is then

$$q(k) = v_f\, k \left(1 - \frac{k}{k_j}\right),$$

a parabola that is zero at $k = 0$ and $k = k_j$ and has its maximum, the capacity, at the critical density:

$$k_c = \frac{k_j}{2}, \qquad q_\text{max} = \frac{v_f k_j}{4}.$$

Small disturbances of the density travel at the wave speed $c(k) = q'(k) = v_f (1 - 2k / k_j)$: forward, with the traffic, below $k_c$ and backward above it. A road at a uniform density $k$ stays uniform and carries the flow $q(k)$ everywhere. For the test road, $v_f = 100$ km/h and $k_j = 120$ veh/km: $q_\text{max} = 3000$ veh/h at $k_c = 60$ veh/km.

![The Greenshields fundamental diagram](figures/fundamental.svg)

*Figure: the flow against the density for the test road, from $v_f k (1 - k / k_j)$ (line), and the flow measured at the ends of a uniform road simulated by `lwr_godunov` at densities from 10 to 110 veh/km (dots).*

**Assumptions and where they break.** One lane group with no overtaking structure, drivers who adjust their speed instantly to the local density, and a speed that is a linear function of the density. Measured fundamental diagrams are not parabolas: the free-flow branch is nearly straight up to capacity, and the congested branch scatters widely, with a capacity drop when a queue forms; triangular (Newell–Daganzo) and other diagrams fit better. The LWR theory itself takes any concave $q(k)$; only the numbers change.

**Derivation outline.** $q = k v$ with $v$ linear in $k$ gives the parabola; $q'(k) = v_f (1 - 2k / k_j)$ vanishes at $k = k_j / 2$, where $q = v_f k_j / 4$. For the wave speed, a small perturbation $\delta k$ of a uniform state obeys the linearised conservation law $\partial_t \delta k + q'(k)\, \partial_x \delta k = 0$, so it is carried at $q'(k)$. See Greenshields, *A study of traffic capacity*, Highway Research Board Proceedings 14 (1935), and Daganzo, *Fundamentals of Transportation and Traffic Operations*, chapter 4.

**Code.** `greenshields_flow` and `greenshields_wave` in `src/lwr.c` evaluate $q(k)$ and $q'(k)$ for a road described by $v_f$ and $k_j$; they return NaN for a road that is not described by positive finite numbers or a density outside $[0, k_j]$.

**Check.** `test_fundamental_diagram`: `greenshields_flow` agrees with $v_f k (1 - k / k_j)$ written out in the test to 10⁻¹² relative at 1201 densities; the largest of 12001 sampled flows is $v_f k_j / 4$ to 10⁻¹² and lies within one sampling step of $k_j / 2$; `greenshields_wave` agrees with a central difference of the written-out flow to 10⁻⁶ of $v_f$; uniform roads at 15, 60 and 100 veh/km stay uniform to 10⁻¹² and pass $q(k)\, t$ vehicles through both ends to 10⁻¹². Measured: the flow agrees exactly at all 1201 densities, the largest sampled flow is 3000 veh/h at exactly 60 veh/km, the wave speed is within $6.6 \times 10^{-12}$ of $v_f$ of the central difference, and the uniform roads stay exactly uniform and pass 131.25, 300 and 166.67 vehicles through each end in 0.1 h, within $1.6 \times 10^{-15}$ of $q(k)\, t$. In the figure the downstream flow of eleven uniform roads is within $4.2 \times 10^{-15}$ of $q(k)$.

## S02 — Shock waves: s = (q₂ − q₁)/(k₂ − k₁)

**Statement.** The density obeys the conservation law

$$\frac{\partial k}{\partial t} + \frac{\partial q(k)}{\partial x} = 0.$$

Where an upstream density $k_1$ meets a downstream density $k_2 > k_1$ (for a concave $q$), the characteristics from both sides run into each other and the density jumps at a shock. Counting the vehicles that cross the moving jump gives its speed, the Rankine–Hugoniot condition

$$s = \frac{q(k_2) - q(k_1)}{k_2 - k_1}, \qquad \text{for Greenshields } s = v_f \left(1 - \frac{k_1 + k_2}{k_j}\right),$$

and the shock is stable because $c(k_1) > s > c(k_2)$ (the Lax entropy condition). Between the ends of a road, vehicles are neither created nor destroyed: the count changes only by the vehicles entering and leaving.

For the test road: 20 → 60 veh/km gives $s = 33.333$ km/h (a platoon catching up with denser but still moving traffic), 30 → 110 veh/km gives $s = -16.667$ km/h and 50 → 100 veh/km gives $s = -25$ km/h (the back of a queue moving upstream).

![Position of three shocks against time](figures/shock.svg)

*Figure: the position where the density crosses $(k_1 + k_2) / 2$ for the three test shocks, from `lwr_godunov` on 400 cells every 0.01 h (dots), and the lines $x = x_0 + s t$ with $s = (q_2 - q_1) / (k_2 - k_1)$.*

**Assumptions and where they break.** Those of S01, and the jump is sharp: drivers decelerate instantly from $v(k_1)$ to $v(k_2)$. Real shocks have a width of a few hundred metres set by reaction times and braking, and stop-and-go waves inside congestion are not described by LWR at all; higher-order and car-following models address them. A first-order scheme smears the jump over a few cells, but the smeared profile keeps its shape and moves at the shock speed, because the scheme is conservative.

**Derivation outline.** Integrate the conservation law over $[a, b]$ with $a < x_s(t) < b$: $\frac{d}{dt} \int_a^b k\, dx = q(k(a)) - q(k(b))$. With $k = k_1$ left and $k_2$ right of the shock, the left side is $(k_1 - k_2)\, \dot x_s$, so $\dot x_s = (q_2 - q_1) / (k_2 - k_1)$. For Greenshields $q_2 - q_1 = v_f (k_2 - k_1)(1 - (k_1 + k_2)/k_j)$. See Lighthill and Whitham, *On kinematic waves II: A theory of traffic flow on long crowded roads*, Proceedings of the Royal Society A 229 (1955), and LeVeque, *Numerical Methods for Conservation Laws*, chapters 3 and 4.

**Code.** `lwr_godunov` in `src/lwr.c` advances the cell densities with the Godunov scheme, $k_i \leftarrow k_i - (\Delta t / \Delta x)(F_{i+1/2} - F_{i-1/2})$, with the flux between cells given by `godunov_flux`: the smaller of the demand of the upstream cell ($q(k)$ below $k_c$, $q_\text{max}$ above) and the supply of the downstream cell ($q_\text{max}$ below $k_c$, $q(k)$ above), which is the exact flux of the Riemann problem at the interface (Daganzo's cell transmission model). The ends of the road are open: the cell beyond each end has the density of the end cell. It returns the vehicles that entered and left through the ends. It returns $-1$ for no cell, a cell length or a time that is not a finite number of the right sign, a Courant number outside $(0, 1]$, a road not described by positive finite numbers, a density outside $[0, k_j]$ or no density array.

**Check.** `test_shock_speed`: for the three shocks on 400, 800 and 1600 cells, the speed fitted by least squares to the crossing position at 91 times from 0.02 to 0.2 h agrees with $(q_2 - q_1) / (k_2 - k_1)$ to 1 %, the crossing lies within 3 cells of $x_0 + s t$ (with $x_0$ = 10 km) at every one of these times, and the vehicle count equals the initial count plus the vehicles entering minus those leaving to 10⁻¹⁰; all 91 crossings are found in all 9 runs. Measured: fitted speeds 33.333207, −16.667149 and −25.000019 km/h on 400 cells against 33.333333, −16.666667 and −25; the largest relative error over the 9 runs is $2.9 \times 10^{-5}$ (30 → 110 veh/km, 400 cells), more than 300 times inside the 1 % bound; the crossing stays within 0.084 cells of $x_0 + s t$, and the vehicle count is conserved to $7.1 \times 10^{-16}$. `test_rejects_bad_input`: the bad calls are refused while a good run is solved.

## S03 — The rarefaction fan at a green light

**Statement.** Where a heavier upstream density meets a lighter downstream one, the characteristics fan out and the density spreads continuously; a jump of this kind, an expansion shock, would violate the entropy condition and does not occur. For a queue at jam density on $x < x_0$ and an empty road on $x > x_0$, released at $t = 0$ (a light turning green), the solution depends on $\xi = (x - x_0) / t$ only:

$$k = k_j \ (\xi \le -v_f), \qquad k = \frac{k_j}{2} \left(1 - \frac{\xi}{v_f}\right) \ (\lvert \xi \rvert < v_f), \qquad k = 0 \ (\xi \ge v_f).$$

The back of the fan moves upstream at $-v_f$ (the last car in the queue starts moving), its front downstream at $v_f$ (the first car leaves at the free-flow speed), and the stop line $x = x_0$ sees the critical density and the capacity flow $v_f k_j / 4$.

![Density of a queue released at a green light](figures/fan.svg)

*Figure: the density 0.08 h after a queue at jam density on the first 10 km of the road is released, from the fan solution (line) and from `lwr_godunov` on 400 cells (dots, every fourth cell).*

**Assumptions and where they break.** Those of S01. In the fan the cars accelerate instantly to the speed of the local density; real queues discharge with a start-up lost time and at a saturation flow lower than the capacity of the parabola. A scheme without the entropy condition, for example one that uses the shock speed at every interface, can keep the initial step frozen in place, because $q(k_j) = q(0) = 0$ makes its Rankine–Hugoniot speed zero.

**Derivation outline.** Along a characteristic $k$ is constant and $x - x_0 = c(k)\, t$; inside the fan every characteristic starts at $(x_0, 0)$, so $c(k) = v_f (1 - 2k / k_j) = \xi$, which gives $k = (k_j / 2)(1 - \xi / v_f)$; the fan joins $k = k_j$ at $\xi = c(k_j) = -v_f$ and $k = 0$ at $\xi = c(0) = v_f$. At $\xi = 0$, $k = k_j / 2$ and the flow is the capacity. See Lighthill and Whitham (1955) and Daganzo, chapter 4.

**Code.** `lwr_godunov` and `godunov_flux` in `src/lwr.c`, as in S02. Taking the smaller of demand and supply gives the capacity flow at an interface with a congested cell upstream and an uncongested one downstream, which is how the Godunov flux opens the fan instead of keeping the step.

**Check.** `test_rarefaction_fan`: on 400, 800 and 1600 cells at 0.08 h, the $L^1$ difference from the fan, divided by $k_j \cdot 2 v_f t$, is at most 1 % and shrinks with every refinement, and the number of vehicles is conserved to 10⁻¹²; all 3 runs are solved. Measured: $4.08 \times 10^{-3}$, $2.33 \times 10^{-3}$ and $1.32 \times 10^{-3}$ on 400, 800 and 1600 cells, falling by a factor of about 1.75 per halving of the cell (an order of about 0.8, set by the corners of the fan at $x_0 \pm v_f t$, where the density has a kink that a first-order scheme rounds off), and vehicles conserved to $1.3 \times 10^{-15}$.
