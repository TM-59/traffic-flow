# 6. Flood routing by the Muskingum method

A flood wave gets lower and longer on its way down a river, because the reach fills before it empties. The Muskingum method describes a reach by two numbers and predicts how much lower the peak arrives. The measured numbers quoted here are printed by `make test` or taken from [figures/values.md](figures/values.md), which `make theory-figs` regenerates.

## S12 — Storage and the peak of the outflow

**Statement.** Let a reach with the inflow $I$ and the outflow $O$ store the volume $S = K\,[xI + (1 - x)O]$ with the travel time $K$ and a weight $0 \le x \le \frac12$. Conservation of volume over a time step $\Delta t$ gives

$$O_{i} = c_0 I_{i} + c_1 I_{i-1} + c_2 O_{i-1}, \qquad c_0 = \frac{\Delta t - 2Kx}{D}, \quad c_1 = \frac{\Delta t + 2Kx}{D}, \quad c_2 = \frac{2K(1 - x) - \Delta t}{D},$$

with $D = 2K(1 - x) + \Delta t$. As $\Delta t \to 0$ this solves $\frac{dS}{dt} = I - O$. For the flood $I(t) = I_p \frac{t}{t_p} e^{1 - t/t_p}$ into an empty reach the solution is

$$O(t) = e^{-rt}(\alpha t + \beta) - \beta e^{-at}, \qquad \alpha = \frac{ac\,(1 + Kxr)}{a - r}, \quad \beta = -\frac{acKx + \alpha}{a - r},$$

with $a = \frac{1}{K(1 - x)}$, $r = 1/t_p$ and $c = e I_p / t_p$, and its maximum is the peak that leaves the reach.

![Inflow and outflow of a flood](figures/flood-routing.svg)

*Figure: a flood that peaks with 100 m³/s after 24 h and the outflow of a reach with $K = 12$ h for $x = 0$, 0.2 and 0.5: `muskingum_route` with steps of 0.1 h (lines) and the exact solution (dots, for $x = 0.2$).*

**Assumptions and where they break.** The storage depends only on the two flows and linearly; no water joins or leaves along the reach. The weight $x$ has no firm physical meaning and is fitted to past floods. For $x > 0$ the outflow first dips below its starting value, which no river does: a rising inflow is counted as storage at once. In steps this shows as a negative $c_0$ when $\Delta t < 2Kx$; between $2Kx$ and $2K(1 - x)$ no coefficient is negative.

**Derivation outline.** Take the mean of the flows at both ends of a step: $\frac{S_i - S_{i-1}}{\Delta t} = \frac{I_i + I_{i-1}}{2} - \frac{O_i + O_{i-1}}{2}$. Insert $S$ and solve for $O_i$. This is the trapezoidal rule for the differential equation, so the error falls with $\Delta t^2$. The equation reads $O' + aO = aI - aKxI'$; the trial $e^{-rt}(\alpha t + \beta)$ gives $\alpha$ and $\beta$ by comparing powers of $t$, and $-\beta e^{-at}$ makes $O(0) = 0$. The [HEC-HMS Technical Reference Manual](https://www.hec.usace.army.mil/confluence/hmsdocs/hmstrm/channel-flow/muskingum-model) of the U.S. Army Corps of Engineers gives the storage relation, the recursion and the range of $x$.

**Code.** `muskingum_coefficients`, `muskingum_route` and `muskingum_storage` in `src/muskingum.c`.

**Check.** `test_peak_attenuation`: for five reaches and floods the attenuation of the peak, $1 - O_{\max}/I_p$, with $\Delta t = 0.1$ h agrees with the exact solution to $1 \times 10^{-3}$ relative, and halving the step divides the largest error by $4 \pm 0.1$. `test_volume`: for 200 random inflows the change of storage is inflow minus outflow at every step to $1 \times 10^{-12}$ of the volume in play, and the coefficients add up to 1. `test_muskingum_refuses`: bad input is refused, and the signs of the coefficients are as stated. Measured: attenuations within $2 \times 10^{-5}$, ratios 4.0000 to 4.0003, volume within $3 \times 10^{-15}$.

## S13 — How much a periodic inflow is reduced

**Statement.** If the inflow varies as a sine of the angular frequency $\omega$ around its mean, the outflow does too, with the same mean and an amplitude smaller by the factor

$$g(\omega) = \sqrt{\frac{1 + (Kx\omega)^2}{1 + (K(1 - x)\,\omega)^2}}.$$

For $x = \frac12$ this is 1: the wave passes undamped, only later. The recursion with the step $\Delta t$ has the same factor with $\frac{2}{\Delta t} \tan \frac{\omega \Delta t}{2}$ in place of $\omega$.

![Reduction of periodic inflows](figures/flood-gain.svg)

*Figure: the factor $g$ against $\omega K$ for $x = 0$, 0.2, 0.4 and 0.5: `muskingum_gain` (lines) and the amplitude of the routed sine (dots, for $x = 0.2$).*

**Assumptions and where they break.** Those of S12. Short waves keep the amplitude $x / (1 - x)$ however short they are, another trace of the inflow that acts on the storage at once. At $x = \frac12$ every sine keeps its amplitude, but sines of different frequency are delayed by different times, so the flood of the first figure still arrives with 98.3 of its 100 m³/s.

**Derivation outline.** With $I = e^{i\omega t}$ and $O = Ge^{i\omega t}$ the storage equation gives $i\omega K[x + (1 - x)G] = 1 - G$, so $G = \frac{1 - i\omega Kx}{1 + i\omega K(1 - x)}$; $g$ is its modulus. The trapezoidal rule replaces the derivative $i\omega$ by $\frac{2}{\Delta t} \frac{e^{i\omega\Delta t} - 1}{e^{i\omega\Delta t} + 1} = i\, \frac{2}{\Delta t} \tan \frac{\omega\Delta t}{2}$.

**Code.** `muskingum_gain` in `src/muskingum.c`.

**Check.** `test_sine_gain`: 100 random reaches with 40 steps per period: the amplitude of the outflow, measured over the last period of 500, agrees with the factor for the replaced frequency to $1 \times 10^{-10}$; for $x = \frac12$ it is 1. Measured: within $3 \times 10^{-14}$.
