/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef TAS_CAMERA_INIT_H
#define TAS_CAMERA_INIT_H
#ifdef MODULE
#define tas_camera_init(fn) module_init(fn)
#else
bool __init msm_camera_core_ready(void);
#define tas_camera_init(fn)				\
static int __init tas_##fn(void)			\
{							\
	if (!msm_camera_core_ready())			\
		return -ENODEV;				\
	return fn();					\
}							\
late_initcall_sync(tas_##fn)
#endif
#endif
