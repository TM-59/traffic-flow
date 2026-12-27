# 5. The hydraulic jump

Below a weir or in a kitchen sink fast shallow water turns abruptly into slow deep water, with foam and noise. Momentum decides how deep the slow water is; energy is lost on the way. The measured numbers quoted here are printed by `make test` or taken from [figures/values.md](figures/values.md), which `make theory-figs` regenerates.

## S10 — The Bélanger equation

**Statement.** In a level rectangular channel let water of depth $y_1$ and Froude number $\mathrm{Fr}_1 = q / \sqrt{g y_1^3} > 1$, with the flow $q$ per unit of width, pass into subcritical flow in a jump. Its depth behind the jump is

$$\frac{y_2}{y_1} = \frac{1}{2} \left(\sqrt{1 + 8\, \mathrm{Fr}_1^2} - 1\right).$$

![Momentum function](figures/jump-momentum.svg)

*Figure: the momentum function $M = q^2/(gy) + y^2/2$ against the depth for $q = 3$ m²/s. The dots mark the pair of depths with equal $M$ for $\mathrm{Fr}_1 = 3$; the dashed line is the critical depth, where $M$ is least.*

**Assumptions and where they break.** Hydrostatic pressure and even speed at both sections, no friction on the bed over the short length of the jump, a level bottom. Below $\mathrm{Fr}_1$ of about 1.7 the surface only undulates, and in a sloping or widening channel the equation needs further terms.

**Derivation outline.** Take the water between a section ahead of the jump and one behind it. Per unit of width and density the pressures push with $\frac{g}{2}(y_1^2 - y_2^2)$, and the momentum changes by $q(q/y_2 - q/y_1)$. Equating the two gives $M(y_1) = M(y_2)$. Dividing by $y_1 - y_2 \ne 0$ leaves $y_1 y_2 (y_1 + y_2) = 2q^2/g$, a quadratic equation for $y_2/y_1$ with the positive root above. The article [Hydraulic jumps in rectangular channels](https://en.wikipedia.org/wiki/Hydraulic_jumps_in_rectangular_channels) gives the same derivation.

**Code.** `conjugate_depth` in `src/jump.c` does not use the equation: it finds the second root of $M(y) = M(y_1)$ on the other side of the critical depth by bisection. `belanger_ratio` is the equation.

**Check.** `test_conjugate_depth`: for 1000 jumps with $\mathrm{Fr}_1$ from 1.1 to 20 and $y_1$ from 1 cm to 3 m the numerical root agrees with the equation to $1 \times 10^{-12}$ relative; force and change of momentum balance, and the conjugate of $y_2$ is $y_1$ again, to $1 \times 10^{-11}$. `test_jump_refuses`: bad input is refused, and at the critical depth there is no jump. Measured: within $2 \times 10^{-15}$ of the equation.

## S11 — Energy lost in the jump

**Statement.** With the specific energy $E = y + q^2/(2gy^2)$, the jump of S10 loses

$$E_1 - E_2 = \frac{(y_2 - y_1)^3}{4\, y_1 y_2} > 0.$$

![Energy lost in a jump](figures/jump-loss.svg)

*Figure: the share $(E_1 - E_2)/E_1$ of the specific energy that is lost against the Froude number ahead of the jump: the formula (line) and the difference of the specific energies at the two depths of `conjugate_depth` (dots).*

**Assumptions and where they break.** Those of S10.

**Derivation outline.** Insert $q^2/g = \frac{1}{2} y_1 y_2 (y_1 + y_2)$ from S10 into $E_1 - E_2 = y_1 - y_2 + \frac{q^2}{2g}\left(\frac{1}{y_1^2} - \frac{1}{y_2^2}\right)$; the terms combine to the cube. Because energy cannot be gained, $y_2 > y_1$: water jumps up, never down. Engineers use the loss to protect the river bed below a dam.

**Code.** `specific_energy` in `src/jump.c`.

**Check.** `test_energy_loss`: for 1000 jumps the difference of the specific energies agrees with the formula to $1 \times 10^{-12} E_1$ and is positive. Measured: within $8 \times 10^{-16} E_1$.
