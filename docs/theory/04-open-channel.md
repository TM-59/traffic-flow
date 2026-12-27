# 4. Open-channel flow and Manning's equation

Water in a river or a canal runs downhill until the friction of the bed balances the slope. The depth at which it does so follows from the flow, the shape of the channel and its roughness, and a dam downstream is felt only as far as the difference from that depth has not died out. The measured numbers quoted here are printed by `make test` or taken from [figures/values.md](figures/values.md), which `make theory-figs` regenerates.

A trapezoidal section with the bottom width $b$ and sides that run out by $z$ per unit of height has, at the depth $y$, the area $A = by + zy^2$, the wetted perimeter $P = b + 2y\sqrt{1 + z^2}$ and the top width $T = b + 2zy$.

## S08 — Normal depth

**Statement.** Uniform flow in a channel of slope $S$ and Manning roughness $n$ carries, in SI units,

$$Q = \frac{1}{n}\, A \left(\frac{A}{P}\right)^{2/3} \sqrt S.$$

This grows with the depth, so every flow has one normal depth $y_n$. For a triangular section ($b = 0$) it is

$$y_n = \left[\frac{Qn}{\sqrt S}\, \frac{\left(2\sqrt{1 + z^2}\right)^{2/3}}{z^{5/3}}\right]^{3/8},$$

and for a very wide one, with the flow $q$ per unit of width, $y_n = (qn / \sqrt S)^{3/5}$.

![Normal depth against the flow](figures/channel-depth.svg)

*Figure: normal depth against the flow for $n = 0.03$, $S = 0.001$ and a rectangular ($b = 10$ m), a trapezoidal ($b = 10$ m, $z = 2$) and a triangular section ($z = 2$): `normal_depth` (lines) and the closed form of the triangle (dots).*

**Assumptions and where they break.** Steady uniform flow in a long straight channel, turbulent and rough, with one roughness for the whole section. Real values of $n$ (0.012 for concrete, 0.03 to 0.05 for natural streams) are judged by eye and are easily 20 % off, which moves the flow by as much. In US customary units the constant is 1.486 instead of 1.

**Derivation outline.** In uniform flow the weight component along the bed balances the friction on the wetted perimeter: $\rho g A S = \tau P$, so $\tau = \rho g R S$ with the hydraulic radius $R = A/P$. With $\tau$ proportional to the square of the mean speed this is Chézy's law $V = C\sqrt{RS}$; Manning's equation is the empirical finding $C = R^{1/6}/n$. Setting $b = 0$ gives $A = zy^2$ and $P = 2y\sqrt{1 + z^2}$, a pure power $y^{8/3}$, which can be inverted. The U.S. Geological Survey states the equation as (1) and (2) in Arcement and Schneider, *Guide for Selecting Manning's Roughness Coefficients*, Water-Supply Paper 2339 (1989).

**Code.** `manning_flow` and, by bisection, `normal_depth` in `src/channel.c`.

**Check.** `test_normal_depth`: for 500 random channels (0.5 to 50 m wide, $z$ up to 3, depths from 3 cm to 16 m) the flow at the computed depth, evaluated in the test, is the given one, and the depth is the one the flow was made from, to $1 \times 10^{-12}$ relative; 500 triangular sections agree with the closed form to $1 \times 10^{-12}$, and rectangular ones $10^8$ m wide with the wide-channel formula to $1 \times 10^{-5}$. `test_channel_refuses`: bad input is refused. Measured: within $2 \times 10^{-15}$, and the wide channels within $1.3 \times 10^{-6}$.

## S09 — Backwater

**Statement.** Where the depth differs from the normal one it changes along the channel (with $x$ downstream) as

$$\frac{dy}{dx} = \frac{S - S_f}{1 - \mathrm{Fr}^2}, \qquad S_f = S \left(\frac{Q}{Q_{\text{Manning}}(y)}\right)^2, \qquad \mathrm{Fr}^2 = \frac{Q^2 T}{g A^3}.$$

In subcritical flow, $\mathrm{Fr} < 1$, the water behind a dam approaches the normal depth upstream; small differences decay by the factor $e$ over the length

$$\ell = \frac{1 - \mathrm{Fr}^2}{2S \left(\dfrac{5T}{3A} - \dfrac{4\sqrt{1 + z^2}}{3P}\right)},$$

with everything evaluated at $y_n$.

![Water surface behind a dam](figures/backwater.svg)

*Figure: depth against the distance upstream of a dam that raises the water of the trapezoidal channel from its normal depth of 2 m to 3 m and to 6 m, by `depth_upstream`.*

**Assumptions and where they break.** The depth changes so gradually that the pressure is hydrostatic, and the friction is that of uniform flow at the same depth. At $\mathrm{Fr} = 1$ the equation has no solution; supercritical flow meets subcritical flow in a hydraulic jump instead.

**Derivation outline.** Friction lowers the total head by $S_f$ per unit of length. The head is the bed level plus $E = y + Q^2/(2gA^2)$, and $dE/dy = 1 - Q^2T/(gA^3)$, which gives the equation. Near $y_n$, $S_f = S(K_n/K)^2$ with $K \propto A^{5/3} P^{-2/3}$, so $dS_f/dy = -2S\,K'/K$ with $K'/K = 5T/(3A) - 2P'/(3P)$ and $P' = 2\sqrt{1 + z^2}$. The linear equation for the difference has the length $\ell$.

**Code.** `depth_upstream` in `src/channel.c` integrates the equation by fourth-order Runge-Kutta steps.

**Check.** `test_backwater_decay`: in at least 200 random channels with $\mathrm{Fr} < 0.8$ a difference of $10^{-6} y_n$ is reduced by $e$ over $\ell$ to $1 \times 10^{-4}$ relative. `test_backwater_distance`: from a dam with 1.5 and 3 times the normal depth, the depth 3 km upstream is such that $\int (1 - \mathrm{Fr}^2)/(S - S_f)\, dy$, evaluated by Simpson's rule, returns the 3 km to $1 \times 10^{-6}$ relative. Measured: 451 channels within $6 \times 10^{-6}$; the distances within $7 \times 10^{-8}$.
