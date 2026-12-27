/* SPDX-License-Identifier: Apache-2.0 */
#ifndef OOOSPLAT_RATTLE_H
#define OOOSPLAT_RATTLE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * All slice pointers must be non-NULL (even when len == 0) and output buffers
 * must not alias input buffers or each other. Every slice length in a call must
 * match the primary length; mismatches return -1 without mutating outputs.
 */

int32_t ooosplat_rattle_source_world_base(
    double r00, double r01, double r02,
    double r10, double r11, double r12,
    double r20, double r21, double r22,
    double c0, double c1, double c2,
    double src_scale,
    const double *raw_z_ptr, size_t raw_z_len,
    const double *rx_ptr, size_t rx_len,
    const double *ry_ptr, size_t ry_len,
    double *out_wx_ptr, size_t out_wx_len,
    double *out_wy_ptr, size_t out_wy_len,
    double *out_wz_ptr, size_t out_wz_len,
    double *out_rwx_ptr, size_t out_rwx_len,
    double *out_rwy_ptr, size_t out_rwy_len,
    double *out_rwz_ptr, size_t out_rwz_len,
    double *out_rn_ptr, size_t out_rn_len);

int32_t ooosplat_rattle_source_world_opt(
    double r00, double r01, double r02,
    double r10, double r11, double r12,
    double r20, double r21, double r22,
    double c0, double c1, double c2,
    double src_scale,
    const double *raw_z_ptr, size_t raw_z_len,
    const double *rx_ptr, size_t rx_len,
    const double *ry_ptr, size_t ry_len,
    double *out_wx_ptr, size_t out_wx_len,
    double *out_wy_ptr, size_t out_wy_len,
    double *out_wz_ptr, size_t out_wz_len,
    double *out_rwx_ptr, size_t out_rwx_len,
    double *out_rwy_ptr, size_t out_rwy_len,
    double *out_rwz_ptr, size_t out_rwz_len,
    double *out_rn_ptr, size_t out_rn_len);

int32_t ooosplat_rattle_depth_err_base(
    double o20, double o21, double o22,
    double oc0, double oc1, double oc2,
    double other_scale,
    const double *wx_ptr, size_t wx_len,
    const double *wy_ptr, size_t wy_len,
    const double *wz_ptr, size_t wz_len,
    const double *obs_raw_ptr, size_t obs_raw_len,
    double *out_cz_ptr, size_t out_cz_len,
    double *out_err_ptr, size_t out_err_len);

int32_t ooosplat_rattle_depth_err_opt(
    double o20, double o21, double o22,
    double oc0, double oc1, double oc2,
    double other_scale,
    const double *wx_ptr, size_t wx_len,
    const double *wy_ptr, size_t wy_len,
    const double *wz_ptr, size_t wz_len,
    const double *obs_raw_ptr, size_t obs_raw_len,
    double *out_cz_ptr, size_t out_cz_len,
    double *out_err_ptr, size_t out_err_len);

/*
 * Fast-path squared-distance guard around dx.hypot(dy) <= 2.5:
 *   1 = guaranteed <= 2.5 (d2 < 6.24)
 *   0 = guaranteed >  2.5 (d2 > 6.26)
 *   2 = delegate to libm hypot(dx, dy) <= 2.5
 */
int32_t ooosplat_rattle_back_proj_guard_base(
    const double *dx_ptr, size_t dx_len,
    const double *dy_ptr, size_t dy_len,
    uint32_t *out_ptr, size_t out_len);

int32_t ooosplat_rattle_back_proj_guard_opt(
    const double *dx_ptr, size_t dx_len,
    const double *dy_ptr, size_t dy_len,
    uint32_t *out_ptr, size_t out_len);

#ifdef __cplusplus
}
#endif

#endif /* OOOSPLAT_RATTLE_H */
