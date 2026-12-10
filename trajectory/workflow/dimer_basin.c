#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { double x, y, z; } Vec3;
static Vec3 vsub(Vec3 a, Vec3 b) { return (Vec3){a.x-b.x, a.y-b.y, a.z-b.z}; }
static Vec3 vcross(Vec3 a, Vec3 b) { return (Vec3){a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x}; }
static double vdot(Vec3 a, Vec3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
static Vec3 vnorm(Vec3 a) { double r = sqrt(vdot(a,a)); return r > 1e-15 ? (Vec3){a.x/r, a.y/r, a.z/r} : a; }

typedef struct {
    Vec3 axes[44];
    double lo[44], hi[44];
    int n_axes;
} PairAxes;

static void build_pair_axes(const Vec3 P[4], const Vec3 Q[4], PairAxes *pa) {
    Vec3 eP[6], eQ[6];
    int pairs[6][2] = {{0,1},{0,2},{0,3},{1,2},{1,3},{2,3}};
    for (int i = 0; i < 6; i++) {
        eP[i] = vsub(P[pairs[i][1]], P[pairs[i][0]]);
        eQ[i] = vsub(Q[pairs[i][1]], Q[pairs[i][0]]);
    }
    int fidx[4][3] = {{0,1,2},{0,1,3},{0,2,3},{1,2,3}};
    Vec3 raw[44];
    int nr = 0;
    for (int i = 0; i < 4; i++) {
        raw[nr++] = vnorm(vcross(vsub(P[fidx[i][1]], P[fidx[i][0]]), vsub(P[fidx[i][2]], P[fidx[i][0]])));
        raw[nr++] = vnorm(vcross(vsub(Q[fidx[i][1]], Q[fidx[i][0]]), vsub(Q[fidx[i][2]], Q[fidx[i][0]])));
    }
    for (int i = 0; i < 6; i++)
        for (int j = 0; j < 6; j++) {
            Vec3 c = vcross(eP[i], eQ[j]);
            if (vdot(c, c) > 1e-12) raw[nr++] = vnorm(c);
        }
    pa->n_axes = 0;
    for (int i = 0; i < nr; i++) {
        Vec3 n = raw[i];
        int dup = 0;
        for (int k = 0; k < pa->n_axes; k++)
            if (fabs(vdot(n, pa->axes[k])) > 1.0 - 1e-11) { dup = 1; break; }
        if (!dup) {
            double minP = 1e9, maxP = -1e9, minQ = 1e9, maxQ = -1e9;
            for (int v = 0; v < 4; v++) {
                double dp = vdot(n, P[v]), dq = vdot(n, Q[v]);
                if (dp < minP) minP = dp; if (dp > maxP) maxP = dp;
                if (dq < minQ) minQ = dq; if (dq > maxQ) maxQ = dq;
            }
            pa->axes[pa->n_axes] = n;
            pa->lo[pa->n_axes] = maxP - minQ;
            pa->hi[pa->n_axes] = maxQ - minP;
            pa->n_axes++;
        }
    }
}

static inline double pair_pen(const PairAxes *pa, Vec3 t) {
    double best_sep = -1e9;
    for (int k = 0; k < pa->n_axes; k++) {
        double nt = pa->axes[k].x * t.x + pa->axes[k].y * t.y + pa->axes[k].z * t.z;
        double s1 = nt - pa->lo[k];
        double s2 = -nt - pa->hi[k];
        double s = (s1 > s2) ? s1 : s2;
        if (s >= 0.0) return 0.0;
        if (s > best_sep) best_sep = s;
    }
    return -best_sep;
}

static PairAxes PA_pp, PA_mm, PA_pm, PA_p_mp, PA_p_mm, PA_m_mp, PA_m_mm;
static Vec3 Tp[4], Tm[4], nTp[4], nTm[4];

static void init_dimer(void) {
    /* Integer scale: shared triangle (4,-2,-2), (-2,4,-2), (-2,-2,4), apices +-(4,4,4). vol4 = 288. */
    Tp[0] = (Vec3){ 4,  4,  4};
    Tp[1] = (Vec3){ 4, -2, -2};
    Tp[2] = (Vec3){-2,  4, -2};
    Tp[3] = (Vec3){-2, -2,  4};

    Tm[0] = (Vec3){-4, -4, -4};
    Tm[1] = Tp[1]; Tm[2] = Tp[2]; Tm[3] = Tp[3];

    for (int i = 0; i < 4; i++) {
        nTp[i] = (Vec3){-Tp[i].x, -Tp[i].y, -Tp[i].z};
        nTm[i] = (Vec3){-Tm[i].x, -Tm[i].y, -Tm[i].z};
    }
    build_pair_axes(Tp, Tp, &PA_pp);
    build_pair_axes(Tm, Tm, &PA_mm);
    build_pair_axes(Tp, Tm, &PA_pm);
    build_pair_axes(Tp, nTp, &PA_p_mp);
    build_pair_axes(Tp, nTm, &PA_p_mm);
    build_pair_axes(Tm, nTp, &PA_m_mp);
    build_pair_axes(Tm, nTm, &PA_m_mm);
}

static double urand(void) { return (double)rand() / ((double)RAND_MAX + 1.0); }
static double nrand(void) {
    double u1 = urand() + 1e-15, u2 = urand();
    return sqrt(-2.0 * log(u1)) * cos(6.283185307179586 * u2);
}

static double eval(const double *x, double *dens_out) {
    Vec3 a1 = {x[0], x[1], x[2]}, a2 = {x[3], x[4], x[5]}, a3 = {x[6], x[7], x[8]};
    Vec3 c  = {x[9], x[10], x[11]};
    Vec3 b[3] = {a1, a2, a3};
    for (int it = 0; it < 15; it++) {
        int ch = 0;
        for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) if (i != j) {
            double d = vdot(b[j], b[j]);
            if (d < 1e-12) continue;
            double mu = round(vdot(b[i], b[j]) / d);
            if (mu != 0.0) { b[i].x -= mu*b[j].x; b[i].y -= mu*b[j].y; b[i].z -= mu*b[j].z; ch = 1; }
        }
        if (!ch) break;
    }
    a1 = b[0]; a2 = b[1]; a3 = b[2];
    double det = fabs(vdot(a1, vcross(a2, a3)));
    if (det < 288.0) return 1e9;
    double area12 = sqrt(vdot(vcross(a1,a2), vcross(a1,a2)));
    double area23 = sqrt(vdot(vcross(a2,a3), vcross(a2,a3)));
    double area31 = sqrt(vdot(vcross(a3,a1), vcross(a3,a1)));
    double hmin = det / fmax(area12, fmax(area23, area31));
    if (hmin < 1.5) return 1e9;

    double dens = 288.0 / det;
    if (dens_out) *dens_out = dens;

    Vec3 adj0 = vcross(a2, a3), adj1 = vcross(a3, a1), adj2 = vcross(a1, a2);
    double sdet = vdot(a1, adj0);
    double f0 = round(vdot(c, adj0)/sdet), f1 = round(vdot(c, adj1)/sdet), f2 = round(vdot(c, adj2)/sdet);
    c.x -= f0*a1.x + f1*a2.x + f2*a3.x;
    c.y -= f0*a1.y + f1*a2.y + f2*a3.y;
    c.z -= f0*a1.z + f1*a2.z + f2*a3.z;

    double pen = 0.0;
    for (int i = -3; i <= 3; i++) for (int j = -3; j <= 3; j++) for (int k = -3; k <= 3; k++) {
        Vec3 t = {i*a1.x + j*a2.x + k*a3.x, i*a1.y + j*a2.y + k*a3.y, i*a1.z + j*a2.z + k*a3.z};
        if (i != 0 || j != 0 || k != 0) {
            if (vdot(t, t) < 300.0) {
                double p1 = pair_pen(&PA_pp, t), p2 = pair_pen(&PA_mm, t), p3 = pair_pen(&PA_pm, t);
                pen += p1*p1 + p2*p2 + p3*p3;
            }
        }
        Vec3 tc = {t.x + c.x, t.y + c.y, t.z + c.z};
        if (vdot(tc, tc) < 300.0) {
            double q1 = pair_pen(&PA_p_mp, tc), q2 = pair_pen(&PA_p_mm, tc);
            double q3 = pair_pen(&PA_m_mp, tc), q4 = pair_pen(&PA_m_mm, tc);
            pen += q1*q1 + q2*q2 + q3*q3 + q4*q4;
        }
    }
    return pen;
}

int main(void) {
    init_dimer();
    srand(99);
    double best_d = 0.0, best_x[12] = {0};

    for (int trial = 0; trial < 40; trial++) {
        double x[12] = {0,-4,4, -4,0,4, 8,8,0, 4,4,0};
        for (int i = 0; i < 12; i++) x[i] += 1.5 * nrand();

        double d = 0, pen = eval(x, &d);
        double step = 0.5;
        for (int stage = 0; stage < 9; stage++) {
            double w_pen = 50.0 * pow(4.0, stage);
            double temp = 0.05 * pow(0.35, stage);
            double cur = w_pen * pen - d;
            for (int it = 0; it < 25000; it++) {
                double nx[12]; memcpy(nx, x, sizeof(x));
                int idx = rand() % 12;
                nx[idx] += step * nrand();
                double nd = 0, npen = eval(nx, &nd);
                if (npen > 1e8) continue;
                double nobj = w_pen * npen - nd;
                if (nobj < cur || urand() < exp((cur - nobj) / temp)) {
                    memcpy(x, nx, sizeof(x));
                    pen = npen; d = nd; cur = nobj;
                }
            }
            step *= 0.5;
        }
        if (pen < 1e-12 && d > best_d) {
            best_d = d;
            memcpy(best_x, x, sizeof(x));
            printf("trial %2d: pen=%.2e dens=%.9f\n", trial, pen, d);
            fflush(stdout);
        }
    }
    printf("BEST DENS: %.9f\n", best_d);
    printf("BEST X:");
    for (int i = 0; i < 12; i++) printf(" %.12f", best_x[i]);
    printf("\n");
    return 0;
}
