/* SPDX-License-Identifier: BSD-2-Clause */
/*
 * Copyright (C) 2023, MediaTek Inc. All rights reserved.
 */

#ifndef _EFUSE_PLATFORM_H_
#define _EFUSE_PLATFORM_H_

#include <stdint.h>

struct mtk_efuse_group_t;

void print_plat_usage(void);

extern struct mtk_efuse_group_t mtk_efuse_groups[];

extern const uint32_t mtk_efuse_groups_num;

#endif /* _EFUSE_PLATFORM_H_ */
