/* SPDX-License-Identifier: GPL-2.0 */
#ifndef FOCALTECH_TRANSSION_H
#define FOCALTECH_TRANSSION_H

int gesture_init_node(void);
int fingerprint_status_init(void);
int GestureIdTranslate(u32 id);
int GestureHandle(void);
extern bool fts_fod_key_pending;

#endif
