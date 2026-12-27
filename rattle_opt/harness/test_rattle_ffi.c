/* SPDX-License-Identifier: Apache-2.0 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ooosplat_rattle.h"

static uint64_t f64_bits(double x) {
    uint64_t b = 0;
    memcpy(&b, &x, sizeof(b));
    return b;
}

static int check_bits(const char *name, size_t idx, double a, double b) {
    if (isnan(a) && isnan(b)) return 0;
    if (f64_bits(a) != f64_bits(b)) {
        fprintf(stderr, "FAIL %s[%zu]: base=%.17g (0x%016lx) != opt=%.17g (0x%016lx)\n",
                name, idx, a, (unsigned long)f64_bits(a), b, (unsigned long)f64_bits(b));
        return 1;
    }
    return 0;
}

static int test_source_world(size_t n) {
    size_t alloc = n ? n : 1;
    double *raw_z = calloc(alloc, sizeof(double));
    double *rx = calloc(alloc, sizeof(double));
    double *ry = calloc(alloc, sizeof(double));
    double *wx_b = calloc(alloc, sizeof(double)), *wy_b = calloc(alloc, sizeof(double)), *wz_b = calloc(alloc, sizeof(double));
    double *rwx_b = calloc(alloc, sizeof(double)), *rwy_b = calloc(alloc, sizeof(double)), *rwz_b = calloc(alloc, sizeof(double)), *rn_b = calloc(alloc, sizeof(double));
    double *wx_o = calloc(alloc, sizeof(double)), *wy_o = calloc(alloc, sizeof(double)), *wz_o = calloc(alloc, sizeof(double));
    double *rwx_o = calloc(alloc, sizeof(double)), *rwy_o = calloc(alloc, sizeof(double)), *rwz_o = calloc(alloc, sizeof(double)), *rn_o = calloc(alloc, sizeof(double));

    for (size_t i = 0; i < n; i++) {
        raw_z[i] = (double)((i * 137) % 65536);
        rx[i] = ((double)(i % 19) - 9.0) * 0.07;
        ry[i] = ((double)(i % 13) - 6.0) * 0.09;
    }
    if (n >= 3) {
        raw_z[n - 1] = NAN;
        rx[n - 2] = -0.0;
        ry[n - 3] = INFINITY;
    }

    int rc1 = ooosplat_rattle_source_world_base(
        0.92, -0.15, 0.36, 0.21, 0.96, -0.18, -0.33, 0.24, 0.91,
        0.3, -0.4, 0.5, 4.25,
        raw_z, n, rx, n, ry, n,
        wx_b, n, wy_b, n, wz_b, n,
        rwx_b, n, rwy_b, n, rwz_b, n, rn_b, n);
    int rc2 = ooosplat_rattle_source_world_opt(
        0.92, -0.15, 0.36, 0.21, 0.96, -0.18, -0.33, 0.24, 0.91,
        0.3, -0.4, 0.5, 4.25,
        raw_z, n, rx, n, ry, n,
        wx_o, n, wy_o, n, wz_o, n,
        rwx_o, n, rwy_o, n, rwz_o, n, rn_o, n);

    int fail = (rc1 != 0 || rc2 != 0);
    for (size_t i = 0; i < n && !fail; i++) {
        fail |= check_bits("wx", i, wx_b[i], wx_o[i]);
        fail |= check_bits("wy", i, wy_b[i], wy_o[i]);
        fail |= check_bits("wz", i, wz_b[i], wz_o[i]);
        fail |= check_bits("rwx", i, rwx_b[i], rwx_o[i]);
        fail |= check_bits("rwy", i, rwy_b[i], rwy_o[i]);
        fail |= check_bits("rwz", i, rwz_b[i], rwz_o[i]);
        fail |= check_bits("rn", i, rn_b[i], rn_o[i]);
    }

    /* Check depth_err using base world outputs */
    double *cz_b = calloc(alloc, sizeof(double)), *err_b = calloc(alloc, sizeof(double));
    double *cz_o = calloc(alloc, sizeof(double)), *err_o = calloc(alloc, sizeof(double));
    rc1 = ooosplat_rattle_depth_err_base(
        -0.31, 0.22, 0.92, -0.15, 0.05, 0.02, 4.25,
        wx_b, n, wy_b, n, wz_b, n, raw_z, n,
        cz_b, n, err_b, n);
    rc2 = ooosplat_rattle_depth_err_opt(
        -0.31, 0.22, 0.92, -0.15, 0.05, 0.02, 4.25,
        wx_b, n, wy_b, n, wz_b, n, raw_z, n,
        cz_o, n, err_o, n);
    fail |= (rc1 != 0 || rc2 != 0);
    for (size_t i = 0; i < n && !fail; i++) {
        fail |= check_bits("cz", i, cz_b[i], cz_o[i]);
        fail |= check_bits("err", i, err_b[i], err_o[i]);
    }

    free(raw_z); free(rx); free(ry);
    free(wx_b); free(wy_b); free(wz_b); free(rwx_b); free(rwy_b); free(rwz_b); free(rn_b);
    free(wx_o); free(wy_o); free(wz_o); free(rwx_o); free(rwy_o); free(rwz_o); free(rn_o);
    free(cz_b); free(err_b); free(cz_o); free(err_o);
    return fail;
}

static int test_back_proj_guard(void) {
    const double dx[] = {0.0, 2.49, 2.4979, 2.5, 2.5021, 3.0, -2.5, NAN, INFINITY, -INFINITY, 1e-300, 1e200, 1.5, 1.5, 1.768, 1.766, 0.0};
    const double dy[] = {0.0, 0.0,  0.0,    0.0, 0.0,    0.0,  0.0, 0.0, 0.0,      0.0,       1e-300, 0.0,   1.5, 2.0, 1.768, 1.766, NAN};
    const size_t n = sizeof(dx) / sizeof(dx[0]);
    uint32_t out_b[32] = {0}, out_o[32] = {0};

    if (ooosplat_rattle_back_proj_guard_base(dx, n, dy, n, out_b, n) != 0) return 1;
    if (ooosplat_rattle_back_proj_guard_opt(dx, n, dy, n, out_o, n) != 0) return 1;

    for (size_t i = 0; i < n; i++) {
        if (out_b[i] != out_o[i]) {
            fprintf(stderr, "FAIL guard[%zu]: base=%u != opt=%u\n", i, out_b[i], out_o[i]);
            return 1;
        }
        int expected_hypot = (hypot(dx[i], dy[i]) <= 2.5);
        if (out_b[i] == 1 && !expected_hypot) {
            fprintf(stderr, "FAIL guard soundness[%zu]: returned 1 (in) but hypot=%.17g > 2.5\n", i, hypot(dx[i], dy[i]));
            return 1;
        }
        if (out_b[i] == 0 && expected_hypot) {
            fprintf(stderr, "FAIL guard soundness[%zu]: returned 0 (out) but hypot=%.17g <= 2.5\n", i, hypot(dx[i], dy[i]));
            return 1;
        }
    }
    /* Verify length-mismatch guard returns -1 */
    if (ooosplat_rattle_back_proj_guard_opt(dx, n, dy, n - 1, out_o, n) != -1) return 1;
    return 0;
}

int main(void) {
    const size_t sizes[] = {0, 1, 3, 4, 5, 7, 8, 9, 17, 257};
    for (size_t s = 0; s < sizeof(sizes) / sizeof(sizes[0]); s++) {
        if (test_source_world(sizes[s]) != 0) {
            fprintf(stderr, "FAILED at n=%zu\n", sizes[s]);
            return 1;
        }
    }
    if (test_back_proj_guard() != 0) {
        fprintf(stderr, "FAILED back_proj_guard\n");
        return 1;
    }
    printf("PASS: ooosplat Rattle C ABI parity (0 ULP, all sizes + edge cases + guard soundness)\n");
    return 0;
}
