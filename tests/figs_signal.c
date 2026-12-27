/* Figures of docs/theory/03-signal-timing.md. */
#include "../src/signal.h"
#include "../src/svg.h"
#include "figs.h"

#include <math.h>
#include <stddef.h>

static const double SAT = 0.5; /* saturation flow, vehicles/s */

/* S06: delay against the degree of saturation for a cycle of 60 s with 30 s of green. */
static int delay(void)
{
    enum { N = 97, D = 10, CARS = 1000000 };
    static double x[N], even[N], sum[N], dx[D], evens[D], poisson[D];
    for (int i = 0; i < N; i++) {
        x[i] = 0.01 * (i + 1);
        double q = x[i] * SAT / 2;
        even[i] = uniform_delay(60, 30, q, SAT);
        sum[i] = even[i] + x[i] * x[i] / (2 * q * (1 - x[i]));
    }
    for (int i = 0; i < D; i++) {
        dx[i] = i < D - 1 ? 0.1 * (i + 1) : 0.95;
        double q = dx[i] * SAT / 2;
        evens[i] = signal_delay(60, 30, 200 * q, 200 * SAT, CARS, 0);
        poisson[i] = signal_delay(60, 30, q, SAT, CARS, 3);
        fprintf(values, "| signal-delay.svg | x = %.2f, C = 60 s, g = 30 s, s = 0.5 /s | uniform delay "
                        "%.3f s, even arrivals at 200 times the flow %.3f s, random arrivals %.3f s |\n",
                dx[i], uniform_delay(60, 30, q, SAT), evens[i], poisson[i]);
    }
    Series s[4] = {{"uniform delay", x, even, N, "#1f77b4", SVG_LINE},
                   {"uniform delay + M/D/1 wait", x, sum, N, "#888888", SVG_LINE},
                   {"simulated, even arrivals", dx, evens, D, "#1f77b4", SVG_DOTS},
                   {"simulated, random arrivals", dx, poisson, D, "#d62728", SVG_DOTS}};
    Chart ch = {"Delay at a signal: 30 s of green in 60 s", "degree of saturation x = q C / (s g)",
                "mean delay (s)", 0, 1, 0, 60, NULL, 0, 5};
    return svg_plot(fig_path("signal-delay.svg"), &ch, s, 4);
}

/* S07: two equal approaches, delay against the cycle length. */
static int webster(void)
{
    enum { C = 3, N = 61, CARS = 400000 };
    static const double lost[C] = {8, 10, 10}, sum[C] = {0.5, 0.6, 0.7};
    static const char *colors[C] = {"#2ca02c", "#1f77b4", "#d62728"};
    static double x[C][N], y[C][N], c0[C][1], d0[C][1];
    static char names[2 * C][48];
    Series s[2 * C];
    for (int k = 0; k < C; k++) {
        double q = sum[k] / 2 * SAT, least = lost[k] / (1 - sum[k]), best = INFINITY, at = NAN;
        c0[k][0] = webster_cycle(lost[k], sum[k]);
        for (int i = 0; i < N; i++) {
            double cycle = x[k][i] = 1.08 * least + (150 - 1.08 * least) * i / (N - 1);
            y[k][i] = signal_delay(cycle, (cycle - lost[k]) / 2, q, SAT, CARS, 11);
            if (!(y[k][i] >= best)) {
                best = y[k][i];
                at = cycle;
            }
        }
        d0[k][0] = signal_delay(c0[k][0], (c0[k][0] - lost[k]) / 2, q, SAT, CARS, 11);
        fprintf(values, "| webster.svg | Y = %.1f, L = %.0f s | C0 = %.1f s with a delay of %.2f s; least "
                        "%.2f s at %.1f s; shortest possible cycle %.1f s |\n",
                sum[k], lost[k], c0[k][0], d0[k][0], best, at, least);
        snprintf(names[2 * k], sizeof names[0], "simulated, Y = %.1f, L = %.0f s", sum[k], lost[k]);
        snprintf(names[2 * k + 1], sizeof names[0], "Webster's C0 = %.1f s", c0[k][0]);
        s[2 * k] = (Series){names[2 * k], x[k], y[k], N, colors[k], SVG_LINE};
        s[2 * k + 1] = (Series){names[2 * k + 1], c0[k], d0[k], 1, colors[k], SVG_DOTS};
    }
    Chart ch = {"Delay of an intersection against the cycle length", "cycle length C (s)",
                "mean delay (s)", 0, 150, 0, 80, NULL, 0, 5};
    return svg_plot(fig_path("webster.svg"), &ch, s, 2 * C);
}

int figs_signal(void)
{
    return delay() | webster();
}
