/* Figures of docs/theory/04-open-channel.md. */
#include "../src/channel.h"
#include "../src/svg.h"
#include "figs.h"

#include <math.h>
#include <stddef.h>

/* S08: normal depth of three sections. */
static int depth(void)
{
    enum { N = 101, D = 10, C = 3 };
    static const Channel shapes[C] = {{0, 2, 0.03, 0.001}, {10, 0, 0.03, 0.001}, {10, 2, 0.03, 0.001}};
    static const char *names[C] = {"triangular, z = 2", "rectangular, b = 10 m", "trapezoidal, b = 10 m, z = 2"};
    static const char *colors[C] = {"#d62728", "#1f77b4", "#2ca02c"};
    static double q[N], y[C][N], dq[D], dy[D];
    Series s[C + 1];
    for (int c = 0; c < C; c++) {
        for (int i = 0; i < N; i++) {
            q[i] = i ? 2.0 * i : 0.05;
            y[c][i] = normal_depth(&shapes[c], q[i]);
        }
        s[c] = (Series){names[c], q, y[c], N, colors[c], SVG_LINE};
        fprintf(values, "| channel-depth.svg | %s, n = 0.03, S = 0.001 | normal depth %.4f m at 20 m3/s, "
                        "%.4f m at 100 m3/s |\n",
                names[c], normal_depth(&shapes[c], 20), normal_depth(&shapes[c], 100));
    }
    for (int i = 0; i < D; i++) { /* z = 2: 2 sqrt(1 + z^2) = sqrt(20) */
        dq[i] = 10 + 20 * i;
        dy[i] = pow(dq[i] * 0.03 / sqrt(0.001) * cbrt(20) / pow(2, 5.0 / 3), 3.0 / 8);
    }
    s[C] = (Series){"triangular, closed form", dq, dy, D, "#d62728", SVG_DOTS};
    Chart ch = {"Normal depth: n = 0.03, S = 0.001", "flow (m3/s)", "normal depth (m)", 0, 200, 0, 10,
                NULL, 0, 5};
    return svg_plot(fig_path("channel-depth.svg"), &ch, s, C + 1);
}

/* S09: the water surface behind a dam. */
static int backwater(void)
{
    enum { N = 101 };
    static const Channel c = {10, 2, 0.03, 0.001};
    static double x[N], y[2][N], normal[N];
    double q = manning_flow(&c, 2);
    for (int i = 0; i < N; i++) {
        x[i] = 0.08 * i;
        normal[i] = 2;
        for (int k = 0; k < 2; k++) {
            y[k][i] = depth_upstream(&c, q, k ? 6 : 3, 1000 * x[i], 100 * i + 1);
        }
    }
    fprintf(values, "| backwater.svg | %.2f m3/s, normal depth 2 m, Froude number %.3f | %.3f m and %.3f m "
                    "at 2 km, %.3f m and %.3f m at 4 km behind dams of 3 m and 6 m |\n",
            q, froude_number(&c, q, 2), y[0][25], y[1][25], y[0][50], y[1][50]);
    Series s[3] = {{"6 m at the dam", x, y[1], N, "#d62728", SVG_LINE},
                   {"3 m at the dam", x, y[0], N, "#1f77b4", SVG_LINE},
                   {"normal depth, 2 m", x, normal, N, "#888888", SVG_LINE}};
    Chart ch = {"Depth behind a dam", "distance upstream of the dam (km)", "depth (m)", 0, 8, 0, 7.5,
                NULL, 0, 5};
    return svg_plot(fig_path("backwater.svg"), &ch, s, 3);
}

int figs_channel(void)
{
    return depth() | backwater();
}
