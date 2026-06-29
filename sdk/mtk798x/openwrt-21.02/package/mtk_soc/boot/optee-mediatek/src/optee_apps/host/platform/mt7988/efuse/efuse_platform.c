// SPDX-License-Identifier: BSD-2-Clause
/*
 * Copyright (C) 2023, MediaTek Inc. All rights reserved.
 */

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <util.h>
#include <mtk_efuse.h>
#include <efuse_common.h>
#include <efuse_platform.h>

MTK_EFUSE_GROUP_FIELDS_INIT(lock_pubk0, MTK_EFUSE_FIELD(SBC_PUBK0_HASH_LOCK));
MTK_EFUSE_GROUP_FIELDS_INIT(lock_pubk1, MTK_EFUSE_FIELD(SBC_PUBK_HASH8_11_LOCK),
					MTK_EFUSE_FIELD(SBC_PUBK_HASH12_15_LOCK));
MTK_EFUSE_GROUP_FIELDS_INIT(disable_pubk0, MTK_EFUSE_FIELD(SBC_PUBK0_HASH_DIS));
MTK_EFUSE_GROUP_FIELDS_INIT(disable_pubk1, MTK_EFUSE_FIELD(SBC_PUBK1_HASH_DIS));
MTK_EFUSE_GROUP_FIELDS_INIT(disable_jtag, MTK_EFUSE_FIELD(JTAG_DIS));
MTK_EFUSE_GROUP_FIELDS_INIT(enable_sbc, MTK_EFUSE_FIELD(SBC_EN));
MTK_EFUSE_GROUP_FIELDS_INIT(enable_ar, MTK_EFUSE_FIELD(AR_EN));
MTK_EFUSE_GROUP_FIELDS_INIT(enable_daa, MTK_EFUSE_FIELD(DAA_EN));
MTK_EFUSE_GROUP_FIELDS_INIT(disable_brom_cmd, MTK_EFUSE_FIELD(BROM_CMD_DIS));
MTK_EFUSE_GROUP_FIELDS_INIT(lock_sec_ctrl, MTK_EFUSE_FIELD(SEC_CTRL_LOCK));
MTK_EFUSE_GROUP_FIELDS_INIT(pubk0_hash, MTK_EFUSE_FIELD(SBC_PUBK0_HASH));
MTK_EFUSE_GROUP_FIELDS_INIT(pubk1_hash, MTK_EFUSE_FIELD(SBC_PUBK1_HASH));
MTK_EFUSE_GROUP_FIELDS_INIT(pubk_hash_384, MTK_EFUSE_FIELD(SBC_PUBK0_HASH),
					   MTK_EFUSE_FIELD(SBC_PUBK1_HASH));
MTK_EFUSE_GROUP_FIELDS_INIT(bl_ar_ver, MTK_EFUSE_FIELD(BL_AR_VER0),
				       MTK_EFUSE_FIELD(BL_AR_VER1),
				       MTK_EFUSE_FIELD(BL_AR_VER2),
				       MTK_EFUSE_FIELD(BL_AR_VER3));
MTK_EFUSE_GROUP_FIELDS_INIT(fw_ar_ver, MTK_EFUSE_FIELD(FW_AR_VER0),
				       MTK_EFUSE_FIELD(FW_AR_VER1));
MTK_EFUSE_GROUP_FIELDS_INIT(huid, MTK_EFUSE_FIELD(HUID0),
				  MTK_EFUSE_FIELD(HUID1),
				  MTK_EFUSE_FIELD(HUID2),
				  MTK_EFUSE_FIELD(HUID3));
MTK_EFUSE_GROUP_FIELDS_INIT(sec_algo, MTK_EFUSE_FIELD(SEC_ALGO_ID));
MTK_EFUSE_GROUP_FIELDS_INIT(roek, MTK_EFUSE_FIELD(AC_KEY0),
				  MTK_EFUSE_FIELD(AC_KEY1),
				  MTK_EFUSE_FIELD(AC_KEY2),
				  MTK_EFUSE_FIELD(AC_KEY3));

static int pre_efuse_sec_algo_write(int argc, char *argv[],
				    struct mtk_efuse_field_t *fields,
				    const uint32_t fields_num,
				    uint8_t *data, uint32_t len, void *priv);

static int pre_efuse_pubk_sha384_write(int argc, char *argv[],
				       struct mtk_efuse_field_t *fields,
				       const uint32_t fields_num,
				       uint8_t *data, uint32_t len, void *priv);

static int post_efuse_sec_algo_read(struct mtk_efuse_field_t *fields,
				    const uint32_t fields_num,
				    uint8_t *data, uint32_t len, void *priv);

struct mtk_efuse_group_t
mtk_efuse_groups[] = {
	MTK_EFUSE_GROUP_INIT_BOOL(lock_pubk0, "lock,unlock"),
	MTK_EFUSE_GROUP_INIT_BOOL(lock_pubk1, "lock,unlock"),
	MTK_EFUSE_GROUP_INIT_BOOL(disable_pubk0, "disable,enable"),
	MTK_EFUSE_GROUP_INIT_BOOL(disable_pubk1, "disable,enable"),
	MTK_EFUSE_GROUP_INIT_BOOL(disable_jtag, "disable,enable"),
	MTK_EFUSE_GROUP_INIT_BOOL(enable_sbc,"enable,disable"),
	MTK_EFUSE_GROUP_INIT_BOOL(enable_ar, "enable,disable"),
	MTK_EFUSE_GROUP_INIT_BOOL(enable_daa, "enable,disable"),
	MTK_EFUSE_GROUP_INIT_BOOL(disable_brom_cmd, "disable,enable"),
	MTK_EFUSE_GROUP_INIT_BOOL(lock_sec_ctrl, "lock,unlock"),
	MTK_EFUSE_GROUP_INIT(pubk0_hash, "",
			     .pre_write = pre_efuse_pubk_sha256_write,
			     .post_read = post_efuse_value_read),
	MTK_EFUSE_GROUP_INIT(pubk1_hash, "",
			     .pre_write = pre_efuse_pubk_sha256_write,
			     .post_read = post_efuse_value_read),
	MTK_EFUSE_GROUP_INIT(pubk_hash_384, "",
			     .pre_write = pre_efuse_pubk_sha384_write,
			     .post_read = post_efuse_value_read),
	MTK_EFUSE_GROUP_INIT(bl_ar_ver, "",
			     .post_read = post_efuse_value_read),
	MTK_EFUSE_GROUP_INIT(fw_ar_ver, "",
			     .post_read = post_efuse_value_read),
	MTK_EFUSE_GROUP_INIT(huid, "",
			     .post_read = post_efuse_value_read),
	MTK_EFUSE_GROUP_INIT(sec_algo, "",
			     .pre_write = pre_efuse_sec_algo_write,
			     .post_read = post_efuse_sec_algo_read),
	MTK_EFUSE_GROUP_INIT(roek, "",
			     .pre_write = pre_efuse_roe_key_write,
			     .write = mtk_efuse_roe_key_write,
			     .post_read = post_efuse_value_read)
};

const uint32_t mtk_efuse_groups_num = ARRAY_SIZE(mtk_efuse_groups);

static const char *const sec_algo[] = {
	[0] = "rsa2048+sha256",
	[1] = "rsa3072+sha256",
	[2] = "rsa3072+sha384",
};

static int pre_efuse_sec_algo_write(int argc, char *argv[],
				    struct mtk_efuse_field_t *fields,
				    const uint32_t fields_num,
				    uint8_t *data, uint32_t len, void *priv)
{
	uint32_t algo_id = 0;

	if (argc < 4) {
		fprintf(stderr, "too few parameters\n");
		return -EINVAL;
	}

	if (!isdigit(*argv[3])) {
		fprintf(stderr, "security algorithm must be a numeric\n");
		return -EINVAL;
	}

	algo_id = strtoul(argv[3], NULL, 10);
	if (algo_id >= ARRAY_SIZE(sec_algo)) {
		fprintf(stderr, "security algorithm out of range\n");
		return -EINVAL;
	}

	data[0] = (uint8_t)(algo_id & 0xff);

	return 0;
}

static int post_efuse_sec_algo_read(struct mtk_efuse_field_t *fields,
				    const uint32_t fields_num,
				    uint8_t *data, uint32_t len, void *priv)
{
	uint32_t algo_id = data[0];

	if (algo_id >= ARRAY_SIZE(sec_algo)) {
		fprintf(stderr, "security algorithm out of range\n");
		return -EINVAL;
	}

	printf("Security Algorithm: %s\n", sec_algo[algo_id]);

	return 0;
}

static int pre_efuse_pubk_sha384_write(int argc, char *argv[],
				       struct mtk_efuse_field_t *fields,
				       const uint32_t fields_num,
				       uint8_t *data, uint32_t len, void *priv)
{
	if (argc < 4) {
		fprintf(stderr, "too few parameters\n");
		return -EINVAL;
	}

	return mtk_efuse_read_file(argv[3], data, len, 0x30);
}

void print_plat_usage(void)
{
	uint32_t i;

	printf("Usage:\n");
	printf(" mtk_efuse [CMD] [OPERATION] [PKEY_HASH_FILE]\n");
	printf(" [CMD] are:\n");
	printf("    pubk0_hash       write [PKEY_HASH_FILE] into PUBK0 hash field\n");
	printf("    pubk1_hash       write [PKEY_HASH_FILE] into PUBK1 hash field\n");
	printf("    lock_pubk0       lock PUBK0 hash field\n");
	printf("    lock_pubk1       lock PUBK1 hash field\n");
	printf("    disable_pubk0    disable PUBK0 hash field\n");
	printf("    disable_pubk1    disable PUBK1 hash field\n");
	printf("    disable_jtag     disable JTAG\n");
	printf("    enable_sbc       enable Secure Boot\n");
	printf("    enable_ar        enable Anti-Rollback\n");
	printf("    enable_daa       enable DAA\n");
	printf("    disable_brom_cmd disable BROM CMD\n");
	printf("    bl_ar_ver        check BL Anti-Rollback Version\n");
	printf("    fw_ar_ver        check FW Anti-Rollback Version\n");
	printf("    huid             check Hardware Unique ID\n");
	printf("    lock_sec_ctrl    lock SEC_CTRL field\n");
	printf("                     locking this field will disallow to configure\n");
	printf("                     some security features anymore including enabling\n");
	printf("                     Secure Boot, Anti-Rollback, Secure Algorithm...\n");
	printf("                     make sure all configurations are done, and will\n");
	printf("                     not be reconfigured in the future before locking\n");
	printf("                     this field\n");
	printf("    sec_algo         Choose Secure Boot algorithm\n");
	for (i = 0; i < ARRAY_SIZE(sec_algo); i++)
		printf("                     %d: %s\n", i, sec_algo[i]);
	printf("    pubk_hash_384    write [PKEY_HASH_FILE] into PUBK sha384 hash field\n");
	printf("    roek             write [ROE_KEY_FILE] into ROEK field\n");
	printf(" [OPERATION] are: r/w\n");
	printf(" Example:\n");
	printf("  @For secure boot:\n");
	printf("    mtk_efuse pubk0_hash w bl2.img.signkeyhash\n");
	printf("    mtk_efuse pubk0_hash r\n");
	printf("    mtk_efuse lock_pubk0 w\n");
	printf("    mtk_efuse enable_sbc w\n");
	printf("    mtk_efuse disable_jtag w\n");
	printf("    mtk_efuse disable_brom_cmd w\n");
	printf("    mtk_efuse sec_algo w 1\n");
	printf("    mtk_efuse pubk_hash_384 w bl2.img.signkeyhash.384\n");
	printf("  @For anti-rollback:\n");
	printf("    mtk_efuse enable_ar w\n");
	printf("  @For fw encryption:\n");
	printf("    mtk_efuse roek w roe_key.key\n");
}
