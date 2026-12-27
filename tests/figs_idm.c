/* Figures of docs/theory/02-car-following.md. */
#include "../src/idm.h"
#include "../src/svg.h"
#include "figs.h"
#include "helpers.h"

#include <math.h>
#include <stddef.h>

static const Idm CAR = {120 / 3.6, 1.6, 2, 0.73, 1.67, 4};
static const char *colors[5] = {"#1f77b4", "#ff7f0e", "#2ca02c", "#d62728", "#9467bd"};

/* S04: ten cars behind a leader at 20 m/s. */
static int gaps(void)
{
    enum { CARS = 10, SHOWN = 5, N = 161 };
    static const double start[CARS] = {60, 25, 45, 30, 70, 36, 36, 36, 36, 36};
    static double t[N], y[SHOWN][N];
    static char names[SHOWN][32];
    double gap[CARS], speed[CARS], want = idm_equilibrium_gap(&CAR, 20), ends[2] = {0, 160},
                                   level[2] = {want, want};
    Series s[SHOWN + 1] = {{"equilibrium gap", ends, level, 2, "#888888", SVG_LINE}};
    for (int i = 0; i < CARS; i++) {
        gap[i] = start[i];
        speed[i] = 20;
    }
    for (int k = 0; k < N; k++) {
        t[k] = k;
        for (int i = 0; i < SHOWN; i++) {
            y[i][k] = gap[i];
        }
        if (idm_platoon(&CAR, 20, CARS, 0.05, 20, gap, speed) != 0) {
            return -1;
        }
    }
    for (int i = 0; i < SHOWN; i++) {
        snprintf(names[i], sizeof names[0], "car %d", i + 1);
        s[i + 1] = (Series){names[i], t, y[i], N, colors[i], SVG_LINE};
        fprintf(values, "| idm-gaps.svg | car %d, leader at 20 m/s | gap %.1f m at the start, %.4f m "
                        "after 160 s (equilibrium %.4f m) |\n",
                i + 1, y[i][0], y[i][N - 1], want);
    }
    Chart ch = {"Gaps behind a leader at 20 m/s", "time (s)", "gap to the car in front (m)", 0, 160, 0,
                80, NULL, 0, 4};
    return svg_plot(fig_path("idm-gaps.svg"), &ch, s, SHOWN + 1);
}

/* S05: a deviation of 1 mm, linear theory and integration. */
static int decay(void)
{
    enum { C = 4, N = 201, D = 21 };
    static const double speeds[C] = {1, 5, 15, 30};
    static double t[N], y[C][N], dt[D], dy[C][D];
    static char names[2 * C][48];
    Series s[2 * C];
    for (int k = 0; k < C; k++) {
        double r[2], se = idm_equilibrium_gap(&CAR, speeds[k]), gap = se + 1e-3, speed = speeds[k];
        double worst = 0;
        int real = idm_decay(&CAR, speeds[k], r);
        for (int i = 0; i < N; i++) {
            t[i] = 0.2 * i;
            y[k][i] = real ? (r[1] * exp(-r[0] * t[i]) - r[0] * exp(-r[1] * t[i])) / (r[1] - r[0])
                           : exp(-r[0] * t[i]) * (cos(r[1] * t[i]) + r[0] / r[1] * sin(r[1] * t[i]));
        }
        for (int i = 0; i < D; i++) {
            dt[i] = 2 * i;
            dy[k][i] = (gap - se) / 1e-3;
            worst = worse(worst, fabs(dy[k][i] - y[k][10 * i]));
            if (idm_platoon(&CAR, speeds[k], 1, 0.01, 200, &gap, &speed) != 0) {
                return -1;
            }
        }
        snprintf(names[2 * k], sizeof names[0], "linear theory, %.0f m/s", speeds[k]);
        snprintf(names[2 * k + 1], sizeof names[0], "integrated, %.0f m/s", speeds[k]);
        s[2 * k] = (Series){names[2 * k], t, y[k], N, colors[k], SVG_LINE};
        s[2 * k + 1] = (Series){names[2 * k + 1], dt, dy[k], D, colors[k], SVG_DOTS};
        fprintf(values, "| idm-decay.svg | %.0f m/s | %s %.5f and %.5f 1/s; integrated deviation within "
                        "%.1e of the linear theory |\n",
                speeds[k], real ? "rates" : "damping and frequency", r[0], r[1], worst);
    }
    Chart ch = {"Decay of a small deviation of the gap", "time (s)", "deviation / initial deviation", 0,
                40, -0.2, 1, NULL, 0, 4};
    return svg_plot(fig_path("idm-decay.svg"), &ch, s, 2 * C);
}

int figs_idm(void)
{
    return gaps() | decay();
}
