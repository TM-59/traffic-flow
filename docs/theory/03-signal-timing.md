# 3. Signal timing and Webster's cycle length

A short cycle wastes the intersection on the seconds lost at every change of the lights; a long one makes everybody wait for a red that lasts. Somewhere in between the delay is least. The measured numbers quoted here are printed by `make test` or taken from [figures/values.md](figures/values.md), which `make theory-figs` regenerates.

## S06 — Uniform delay

**Statement.** Vehicles arrive evenly at the flow $q$ at a signal of cycle $C$ with the effective green $g$ and leave a queue at the saturation flow $s$. If the green clears the arrivals of a cycle, $qC \le sg$, their mean delay is

$$d = \frac{C\,(1 - g/C)^2}{2\,(1 - q/s)}.$$

![Delay against the flow for even and random arrivals](figures/signal-delay.svg)

*Figure: mean delay against the degree of saturation $x = qC / (sg)$ for $C = 60$ s, $g = 30$ s and $s = 0.5$ vehicles/s: the uniform delay and its sum with the wait of an M/D/1 queue of the same capacity (lines), and `signal_delay` with even arrivals at 200 times the flow and with random arrivals (dots).*

**Assumptions and where they break.** Even arrivals, a queue that leaves at a constant rate, no queue left over at the end of green. With random arrivals some cycles bring more than the green can serve, and the delay grows without bound as $x$ approaches 1, which the uniform delay does not show.

**Derivation outline.** During the red, of length $r = C - g$, a queue $qr$ builds up; it then shrinks at the rate $s - q$ and is gone after $qr / (s - q)$. The queue against time is a triangle of height $qr$ and base $r + qr/(s - q) = r / (1 - q/s)$. Its area is the total delay of a cycle; divided by the $qC$ vehicles of the cycle it is $r^2 / (2C(1 - q/s))$. The *Fundamentals of Transportation* wikibook, chapter Traffic Signals, states the same formula with $(q/s) = \min(1, X)\, g/C$.

**Code.** `uniform_delay` in `src/signal.c`. `signal_delay` sends vehicles one by one through the signal: each needs $1/s$ seconds of green after the one before it. A cycle begins with red, so that already the first one has its queue.

**Check.** `test_uniform_delay`: 200 random signals with flows of up to 70 vehicles/s, so that single vehicles hardly matter: the simulated mean delay is within 0.05 s of the formula. `test_always_green`: with random arrivals and a signal that is always green the simulated delay is the wait $x / (2s(1 - x))$ of the M/D/1 queue within 2 % for $x = 0.3, 0.6, 0.8$. `test_signal_refuses`: bad input is refused. Measured: within 0.011 s; M/D/1 within 0.22 %.

## S07 — The delay is least near Webster's cycle length

**Statement.** Let $L$ be the lost time per cycle and $Y$ the sum of the flow ratios $q/s$ of the critical approaches, and share the green in proportion to the flow ratios. The delay of random arrivals grows without bound as the cycle shrinks to $L / (1 - Y)$, grows in proportion to the cycle when it is long, and is least near

$$C_0 = \frac{1.5\,L + 5}{1 - Y} \quad \text{(seconds)}.$$

The minimum is flat: over the intersections checked here the delay at $C_0$ is at most 10 % above the least one, which lies between $0.6\,C_0$ and $1.5\,C_0$.

![Delay of an intersection against the cycle length](figures/webster.svg)

*Figure: simulated mean delay of two approaches with $s = 0.5$ vehicles/s against the cycle length for $Y = 0.5$ ($L = 8$ s), 0.6 and 0.7 ($L = 10$ s); the dots mark $C_0$.*

**Assumptions and where they break.** Fixed times, isolated intersection, random arrivals of constant flow, $Y < 1$. The formula is a fit, not a law: the 1.5 and the 5 s stand for the balance of the two terms below over ordinary flows. Near $Y = 1$ it asks for cycles much longer than anyone would run. In the simulation a vehicle whose $1/s$ seconds of green are cut by a red waits for the rest, so cycles whose green fits a whole number of vehicles come out about 0.3 s better; the point at $C_0 = 50$ s, with room for exactly 10 vehicles, lies below its curve for this reason.

**Derivation outline.** The greens must serve the arrivals of a cycle: $C - L \ge YC$, hence $C > L / (1 - Y)$. Above this limit the delay is the uniform delay of S06, which grows like $C$, plus the delay of cycles with more arrivals than the green can serve, close to the wait $x^2 / (2q(1 - x))$ of an M/D/1 queue with the capacity of the approach as its service rate, which falls as the cycle grows. Webster fitted the minimum of the sum by the expression above. The *Fundamentals of Transportation* wikibook, chapter Traffic Signals, section Cycle Length Calculation, gives the formula and cites Webster, *Traffic Signal Settings*, Road Research Technical Paper 39 (1958), which was not available for this page.

**Code.** `webster_cycle` in `src/signal.c`; the delays come from `signal_delay`.

**Check.** `test_webster_cycle`: five intersections with $Y$ from 0.5 to 0.8 and $L$ from 8 to 12 s, one of them with unequal flows, and cycles from $C_0 / 2$ to $2 C_0$ in steps of $C_0 / 20$, 200000 vehicles per approach with the same arrivals for every cycle: the cycle of least delay lies between $0.6\,C_0$ and $1.5\,C_0$, and the delay at $C_0$ is at most 10 % above the least. Measured: the least delay at 0.95 to 1.05 $C_0$; the delay at $C_0$ at most 1.5 % above it.
