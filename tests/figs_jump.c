/* Figures of docs/theory/05-hydraulic-jump.md. */
#include "../src/jump.h"
#include "../src/svg.h"
#include "figs.h"

#include <math.h>
#include <stddef.h>

static const double G = 9.80665;

/* S10: the momentum function and one pair of conjugate depths. */
static int momentum(void)
{
    enum { N = 200 };
    static double y[N], m[N], jx[2], jy[2];
    double q = 3;
    for (int i = 0; i < N; i++) {
        y[i] = 0.15 + 2.35 * i / (N - 1);
        m[i] = momentum_function(q, y[i]);
    }
    jx[0] = cbrt(q * q / (9 * G)); /* Fr = 3 */
    jx[1] = conjugate_depth(q, jx[0]);
    jy[0] = momentum_function(q, jx[0]);
    jy[1] = momentum_function(q, jx[1]);
    fprintf(values, "| jump-momentum.svg | q = 3 m2/s, Froude number 3 | depth %.4f m ahead of the jump, "
                    "%.4f m behind it, ratio %.4f; critical depth %.4f m |\n",
            jx[0], jx[1], jx[1] / jx[0], cbrt(q * q / G));
    Series s[2] = {{"momentum function M", y, m, N, "#1f77b4", SVG_LINE},
                   {"ahead of and behind the jump", jx, jy, 2, "#d62728", SVG_DOTS}};
    Chart ch = {"Depths with the same momentum, q = 3 m2/s", "depth y (m)", "M (m2)", 0, 2.5, 0, 5,
                "critical depth", cbrt(q * q / G), 5};
    return svg_plot(fig_path("jump-momentum.svg"), &ch, s, 2);
}

/* S11: the share of the energy lost. */
static int loss(void)
{
    enum { N = 181, D = 9 };
    static double x[N], y[N], dx[D], dy[D];
    for (int i = 0; i < N; i++) {
        x[i] = 1 + 0.05 * i;
        double r = belanger_ratio(x[i]);
        y[i] = pow(r - 1, 3) / (4 * r) / (1 + x[i] * x[i] / 2);
    }
    for (int i = 0; i < D; i++) {
        dx[i] = 1.5 + i;
        double q = dx[i] * sqrt(G), before = specific_energy(q, 1);
        dy[i] = 1 - specific_energy(q, conjugate_depth(q, 1)) / before;
        fprintf(values, "| jump-loss.svg | Froude number %.1f | depth ratio %.4f, %.2f %% of the specific "
                        "energy lost |\n",
                dx[i], conjugate_depth(q, 1), 100 * dy[i]);
    }
    Series s[2] = {{"(y2 - y1)^3 / (4 y1 y2 E1)", x, y, N, "#1f77b4", SVG_LINE},
                   {"from the computed depths", dx, dy, D, "#d62728", SVG_DOTS}};
    Chart ch = {"Energy lost in a hydraulic jump", "Froude number ahead of the jump",
                "share of the specific energy lost", 0, 10, 0, 1, NULL, 0, 5};
    return svg_plot(fig_path("jump-loss.svg"), &ch, s, 2);
}

int figs_jump(void)
{
    return momentum() | loss();
}
