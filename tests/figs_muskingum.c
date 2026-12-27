/* Figures of docs/theory/06-flood-routing.md. */
#include "../src/muskingum.h"
#include "../src/svg.h"
#include "figs.h"

#include <math.h>
#include <stddef.h>

/* S12: a flood of 100 m3/s that peaks after 24 h, K = 12 h. */
static int flood(void)
{
    enum { N = 1201, D = 12, C = 3 };
    static const double weights[C] = {0, 0.2, 0.5};
    static const char *names[C] = {"outflow, x = 0", "outflow, x = 0.2", "outflow, x = 0.5"};
    static const char *colors[C] = {"#2ca02c", "#d62728", "#9467bd"};
    static double t[N], in[N], out[C][N], dt[D], exact[D];
    Series s[C + 2];
    for (int i = 0; i < N; i++) {
        t[i] = 0.1 * i;
        in[i] = 100 * t[i] / 24 * exp(1 - t[i] / 24);
    }
    s[0] = (Series){"inflow", t, in, N, "#1f77b4", SVG_LINE};
    for (int c = 0; c < C; c++) {
        double peak = 0, at = 0;
        if (muskingum_route(12, weights[c], 0.1, in, N, 0, out[c]) != 0) {
            return 1;
        }
        for (int i = 0; i < N; i++) {
            if (out[c][i] > peak) {
                peak = out[c][i];
                at = t[i];
            }
        }
        fprintf(values, "| flood-routing.svg | K = 12 h, x = %.1f | peak %.2f m3/s after %.1f h; inflow "
                        "peak 100 m3/s after 24 h |\n",
                weights[c], peak, at);
        s[c + 1] = (Series){names[c], t, out[c], N, colors[c], SVG_LINE};
    }
    double a = 1 / 9.6, r = 1 / 24.0, q = 100 * exp(1) / 24; /* the exact outflow for x = 0.2 */
    double alpha = a * q * (1 + 2.4 * r) / (a - r), beta = -(a * q * 2.4 + alpha) / (a - r);
    for (int i = 0; i < D; i++) {
        dt[i] = 5 + 10 * i;
        exact[i] = exp(-r * dt[i]) * (alpha * dt[i] + beta) - beta * exp(-a * dt[i]);
    }
    s[C + 1] = (Series){"exact, x = 0.2", dt, exact, D, "#d62728", SVG_DOTS};
    Chart ch = {"A flood through a reach with K = 12 h", "time (h)", "flow (m3/s)", 0, 120, -20, 100,
                NULL, 0, 6};
    return svg_plot(fig_path("flood-routing.svg"), &ch, s, C + 2);
}

/* The amplitude of the outflow for a sine with 400 steps per period, measured over the last one. */
static double amplitude(double k, double x, double omega)
{
    enum { PERIOD = 400, N = 100 * PERIOD };
    static double in[N], out[N];
    double w = 2 * acos(-1) / PERIOD, cosine = 0, sine = 0;
    for (int i = 0; i < N; i++) {
        in[i] = sin(w * i);
    }
    if (muskingum_route(k, x, w / omega, in, N, 0, out) != 0) {
        return NAN;
    }
    for (int i = N - PERIOD; i < N; i++) {
        cosine += 2.0 / PERIOD * out[i] * cos(w * i);
        sine += 2.0 / PERIOD * out[i] * sin(w * i);
    }
    return hypot(cosine, sine);
}

/* S13: the gain against omega K. */
static int gain(void)
{
    enum { N = 101, D = 10, C = 4 };
    static const double weights[C] = {0.5, 0.4, 0.2, 0};
    static const char *names[C] = {"x = 0.5", "x = 0.4", "x = 0.2", "x = 0"};
    static const char *colors[C] = {"#9467bd", "#1f77b4", "#d62728", "#2ca02c"};
    static double x[N], y[C][N], dx[D], dy[D];
    Series s[C + 1];
    for (int c = 0; c < C; c++) {
        for (int i = 0; i < N; i++) {
            x[i] = 0.1 * i;
            y[c][i] = muskingum_gain(1, weights[c], x[i]);
        }
        s[c] = (Series){names[c], x, y[c], N, colors[c], SVG_LINE};
    }
    for (int i = 0; i < D; i++) {
        dx[i] = 0.5 + i;
        dy[i] = amplitude(1, 0.2, dx[i]);
        fprintf(values, "| flood-gain.svg | omega K = %.1f, x = 0.2 | factor %.5f, amplitude of the routed "
                        "sine %.5f |\n",
                dx[i], muskingum_gain(1, 0.2, dx[i]), dy[i]);
    }
    s[C] = (Series){"routed sine, x = 0.2", dx, dy, D, "#d62728", SVG_DOTS};
    Chart ch = {"Reduction of periodic inflows", "omega K", "amplitude of outflow / inflow", 0, 10, 0, 1.2,
                NULL, 0, 5};
    return svg_plot(fig_path("flood-gain.svg"), &ch, s, C + 1);
}

int figs_muskingum(void)
{
    return flood() | gain();
}
