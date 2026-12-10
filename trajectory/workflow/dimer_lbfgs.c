#include <math.h>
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

/* Returns pen^2 and accumulates d(pen^2)/dt into gt */
static inline double pair_pen2_grad(const PairAxes *pa, Vec3 t, Vec3 *gt) {
    double best_sep = -1e9;
    int best_k = -1, best_side = 0;
    for (int k = 0; k < pa->n_axes; k++) {
        double nt = pa->axes[k].x * t.x + pa->axes[k].y * t.y + pa->axes[k].z * t.z;
        double s1 = nt - pa->lo[k];
        double s2 = -nt - pa->hi[k];
        if (s1 >= 0.0 || s2 >= 0.0) return 0.0;
        if (s1 > best_sep) { best_sep = s1; best_k = k; best_side = 1; }
        if (s2 > best_sep) { best_sep = s2; best_k = k; best_side = -1; }
    }
    double p = -best_sep;
    /* sep = side * (n.t) - bound => p = bound - side * (n.t) => dp2/dt = -2*p*side*n */
    double f = -2.0 * p * best_side;
    gt->x += f * pa->axes[best_k].x;
    gt->y += f * pa->axes[best_k].y;
    gt->z += f * pa->axes[best_k].z;
    return p * p;
}

static PairAxes PA_pp, PA_mm, PA_pm, PA_p_mp, PA_p_mm, PA_m_mp, PA_m_mm;
static Vec3 Tp[4], Tm[4], nTp[4], nTm[4];

void init_dimer(void) {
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

/* Evaluates w_pen * pen - dens and its gradient */
double eval_obj_grad(const double *x, double w_pen, double *grad, double *pen_out, double *dens_out) {
    Vec3 a1 = {x[0], x[1], x[2]}, a2 = {x[3], x[4], x[5]}, a3 = {x[6], x[7], x[8]};
    Vec3 c  = {x[9], x[10], x[11]};

    Vec3 c23 = vcross(a2, a3), c31 = vcross(a3, a1), c12 = vcross(a1, a2);
    double sdet = vdot(a1, c23);
    double det = fabs(sdet);
    double sgn = (sdet >= 0.0) ? 1.0 : -1.0;
    if (det < 200.0) {
        if (pen_out) *pen_out = 1e9;
        if (dens_out) *dens_out = 0.0;
        memset(grad, 0, 12 * sizeof(double));
        return 1e9;
    }
    double dens = 288.0 / det;
    if (dens_out) *dens_out = dens;

    double pen = 0.0;
    Vec3 ga1 = {0,0,0}, ga2 = {0,0,0}, ga3 = {0,0,0}, gc = {0,0,0};
    for (int i = -4; i <= 4; i++) for (int j = -4; j <= 4; j++) for (int k = -4; k <= 4; k++) {
        Vec3 t = {i*a1.x + j*a2.x + k*a3.x, i*a1.y + j*a2.y + k*a3.y, i*a1.z + j*a2.z + k*a3.z};
        if (i != 0 || j != 0 || k != 0) {
            if (vdot(t, t) < 320.0) {
                Vec3 gt = {0,0,0};
                pen += pair_pen2_grad(&PA_pp, t, &gt);
                pen += pair_pen2_grad(&PA_mm, t, &gt);
                pen += pair_pen2_grad(&PA_pm, t, &gt);
                ga1.x += i * gt.x; ga1.y += i * gt.y; ga1.z += i * gt.z;
                ga2.x += j * gt.x; ga2.y += j * gt.y; ga2.z += j * gt.z;
                ga3.x += k * gt.x; ga3.y += k * gt.y; ga3.z += k * gt.z;
            }
        }
        Vec3 tc = {t.x + c.x, t.y + c.y, t.z + c.z};
        if (vdot(tc, tc) < 320.0) {
            Vec3 gtc = {0,0,0};
            pen += pair_pen2_grad(&PA_p_mp, tc, &gtc);
            pen += pair_pen2_grad(&PA_p_mm, tc, &gtc);
            pen += pair_pen2_grad(&PA_m_mp, tc, &gtc);
            pen += pair_pen2_grad(&PA_m_mm, tc, &gtc);
            ga1.x += i * gtc.x; ga1.y += i * gtc.y; ga1.z += i * gtc.z;
            ga2.x += j * gtc.x; ga2.y += j * gtc.y; ga2.z += j * gtc.z;
            ga3.x += k * gtc.x; ga3.y += k * gtc.y; ga3.z += k * gtc.z;
            gc.x += gtc.x; gc.y += gtc.y; gc.z += gtc.z;
        }
    }
    if (pen_out) *pen_out = pen;

    /* d(-dens)/da_m = +(288 / det^2) * sgn * adj_m */
    double dd = 288.0 * sgn / (det * det);
    grad[0]  = w_pen * ga1.x + dd * c23.x;
    grad[1]  = w_pen * ga1.y + dd * c23.y;
    grad[2]  = w_pen * ga1.z + dd * c23.z;
    grad[3]  = w_pen * ga2.x + dd * c31.x;
    grad[4]  = w_pen * ga2.y + dd * c31.y;
    grad[5]  = w_pen * ga2.z + dd * c31.z;
    grad[6]  = w_pen * ga3.x + dd * c12.x;
    grad[7]  = w_pen * ga3.y + dd * c12.y;
    grad[8]  = w_pen * ga3.z + dd * c12.z;
    grad[9]  = w_pen * gc.x;
    grad[10] = w_pen * gc.y;
    grad[11] = w_pen * gc.z;

    return w_pen * pen - dens;
}
