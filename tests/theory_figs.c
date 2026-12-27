/* Regenerates the figures of docs/theory and the measured values quoted there:
 *   ./theory_figs docs/theory/figures
 * The figures of docs/theory/01-lwr.md are here, those of the other pages in tests/figs_<model>.c.
 * Every value is computed by the models of src/; nothing is drawn by hand. */
#include "../src/lwr.h"
#include "../src/svg.h"
#include "figs.h"

#include <math.h>
#include <stdio.h>

enum { N = 400, MAXN = 1600 };

static const Greenshields road = {100.0, 120.0};
static const double LENGTH = 20.0, X0 = 10.0, CFL = 0.9;

static char dir[512];
FILE *values;

const char *fig_path(const char *name)
{
    static char buf[600];
    snprintf(buf, sizeof buf, "%s/%s", dir, name);
    return buf;
}

/* S01: the fundamental diagram and the flow through uniform roads. */
static int fundamental(void)
{
    static double kx[121], qy[121], k[N], dk[11], dq[11];
    for (int i = 0; i <= 120; i++) {
        kx[i] = i;
        qy[i] = road.vf * kx[i] * (1 - kx[i] / road.kj) / 1000;
    }
    double worst = 0, t = 0.1;
    for (int c = 0; c < 11; c++) {
        double in, out;
        dk[c] = 10.0 * (c + 1);
        for (int i = 0; i < N; i++) {
            k[i] = dk[c];
        }
        if (lwr_godunov(road, LENGTH / N, N, k, t, CFL, &in, &out) != 0) {
            return -1;
        }
        double d = fabs(out / t - greenshields_flow(road, dk[c])) / greenshields_flow(road, dk[c]);
        dq[c] = out / t / 1000;
        worst = d <= worst ? worst : d;
    }
    fprintf(values,
            "| fundamental.svg | vf = 100 km/h, kj = 120 veh/km; uniform roads at 10 to 110 veh/km, "
            "400 cells, 0.1 h | capacity %.6f veh/h at %.1f veh/km; flow at the downstream end within "
            "%.1e of q(k) |\n",
            greenshields_flow(road, road.kj / 2), road.kj / 2, worst);
    Series s[2] = {{"q = vf k (1 - k / kj)", kx, qy, 121, "#1f77b4", SVG_LINE},
                   {"lwr_godunov, uniform road", dk, dq, 11, "#d62728", SVG_DOTS}};
    Chart ch = {"Greenshields fundamental diagram", "density k (veh/km)", "flow q (1000 veh/h)", 0, 120,
                0, 3.6, "capacity at kj / 2", 60, 6};
    return svg_plot(fig_path("fundamental.svg"), &ch, s, 2);
}

/* S02: the crossing position of three shocks every 0.01 h. */
static int shock(void)
{
    static const double cases[3][2] = {{20, 60}, {30, 110}, {50, 100}};
    static const char *colors[3] = {"#2ca02c", "#ff7f0e", "#d62728"};
    static const char *names[3] = {"20 -> 60 veh/km", "30 -> 110 veh/km", "50 -> 100 veh/km"};
    static double k[N], tx[3][21], xy[3][21], lt[3][2], lx[3][2];
    Series s[6];
    double dx = LENGTH / N;
    for (int c = 0; c < 3; c++) {
        double k1 = cases[c][0], k2 = cases[c][1], mid = (k1 + k2) / 2;
        double sp = (greenshields_flow(road, k2) - greenshields_flow(road, k1)) / (k2 - k1);
        double now = 0, worst = 0;
        for (int i = 0; i < N; i++) {
            k[i] = (i + 0.5) * dx < X0 ? k1 : k2;
        }
        for (int j = 0; j <= 20; j++) {
            double t = 0.01 * j;
            if (lwr_godunov(road, dx, N, k, t - now, CFL, NULL, NULL) != 0) {
                return -1;
            }
            now = t;
            double x = NAN;
            for (int i = 0; i + 1 < N; i++) {
                if (k[i] < mid && k[i + 1] >= mid) {
                    x = (i + 0.5) * dx + dx * (mid - k[i]) / (k[i + 1] - k[i]);
                    break;
                }
            }
            tx[c][j] = t;
            xy[c][j] = x;
            if (j >= 2) {
                double d = fabs(x - (X0 + sp * t)) / dx;
                worst = d <= worst ? worst : d;
            }
        }
        double fit = (xy[c][20] - xy[c][2]) / (tx[c][20] - tx[c][2]);
        fprintf(values,
                "| shock.svg | %s, 400 cells | s = %.6f km/h from (q2 - q1)/(k2 - k1); crossing moved "
                "at %.6f km/h from 0.02 h to 0.2 h; largest distance from x0 + s t %.3f cells |\n",
                names[c], sp, fit, worst);
        lt[c][0] = 0;
        lt[c][1] = 0.2;
        lx[c][0] = X0;
        lx[c][1] = X0 + sp * 0.2;
        Series line = {"x0 + s t", lt[c], lx[c], 2, colors[c], SVG_LINE};
        Series dots = {names[c], tx[c], xy[c], 21, colors[c], SVG_DOTS};
        s[2 * c] = line;
        s[2 * c + 1] = dots;
    }
    Chart ch = {"Shock position against time", "time t (h)", "position x (km)", 0, 0.2, 0, 32, NULL,
                0, 4};
    return svg_plot(fig_path("shock.svg"), &ch, s, 6);
}

/* S03: the density of a queue released at a green light, and the L1 difference on three grids. */
static int fan(void)
{
    static double k[MAXN], ex[201], ey[201], px[N / 4], py[N / 4];
    const double t = 0.08;
    double err[3];
    for (int g = 0; g < 3; g++) {
        int n = N << g;
        double dx = LENGTH / n, l1 = 0;
        for (int i = 0; i < n; i++) {
            k[i] = (i + 0.5) * dx < X0 ? road.kj : 0;
        }
        if (lwr_godunov(road, dx, n, k, t, CFL, NULL, NULL) != 0) {
            return -1;
        }
        for (int i = 0; i < n; i++) {
            double xi = ((i + 0.5) * dx - X0) / t;
            double want = xi <= -road.vf ? road.kj
                                         : (xi >= road.vf ? 0 : road.kj / 2 * (1 - xi / road.vf));
            l1 += fabs(k[i] - want) * dx;
        }
        err[g] = l1 / (road.kj * 2 * road.vf * t);
        if (g == 0) {
            for (int i = 0; i < N / 4; i++) {
                px[i] = (4 * i + 2.5) * dx;
                py[i] = k[4 * i + 2];
            }
        }
    }
    fprintf(values,
            "| fan.svg | queue at 120 veh/km on the first 10 km released at t = 0, density at 0.08 h "
            "| L1 difference from the fan over kj 2 vf t: %.3e, %.3e and %.3e on 400, 800 and 1600 "
            "cells |\n",
            err[0], err[1], err[2]);
    for (int i = 0; i <= 200; i++) {
        ex[i] = 0.1 * i;
        double xi = (ex[i] - X0) / t;
        ey[i] = xi <= -road.vf ? road.kj : (xi >= road.vf ? 0 : road.kj / 2 * (1 - xi / road.vf));
    }
    Series s[2] = {{"fan (kj/2)(1 - (x - x0)/(vf t))", ex, ey, 201, "#1f77b4", SVG_LINE},
                   {"lwr_godunov, 400 cells", px, py, N / 4, "#d62728", SVG_DOTS}};
    Chart ch = {"A queue released at a green light, 0.08 h later", "position x (km)",
                "density k (veh/km)", 0, 20, 0, 140, "stop line", X0, 7};
    return svg_plot(fig_path("fan.svg"), &ch, s, 2);
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "usage: %s <figures directory>\n", argv[0]);
        return 2;
    }
    snprintf(dir, sizeof dir, "%s", argv[1]);
    values = fopen(fig_path("values.md"), "w");
    if (!values) {
        return 1;
    }
    fprintf(values, "# Measured values\n\nWritten by `make theory-figs` (tests/theory_figs.c); do not "
                    "edit by hand.\n\n| Figure | Point | Value |\n|---|---|---|\n");
    int rc = fundamental() | shock() | fan() | figs_idm() | figs_signal() | figs_channel() | figs_jump() | figs_muskingum();
    return (fclose(values) == 0 && rc == 0) ? 0 : 1;
}
