CFG_MTK_EFUSE_HAVE_SRC ?= n
ifeq ($(CFG_MTK_EFUSE_HAVE_SRC),n)
EFUSE_LIB=core/drivers/mediatek/platform/$(PLATFORM_FLAVOR)/efuse/release/libefuse.a
ifneq ($(wildcard $(EFUSE_LIB)),)
LDADD += $(EFUSE_LIB)
else
srcs-y += ../../../common/efuse/efuse_stubs.c
endif
endif

CFG_MTK_EFUSE_FIELD_NORMAL ?= y
CFG_MTK_ANTI_ROLLBACK ?= n
CFG_MTK_EFUSE_FIELD_ROEK ?= n
CFG_MTK_EFUSE_FIELD_ADVANCED ?= n

ifeq ($(CFG_MTK_SEC_PROVISION),y)
CFG_MTK_EFUSE_FIELD_ROE_KEY=y
else ifeq ($(CFG_MTK_KERNEL_ENCRYPTION),y)
CFG_MTK_EFUSE_FIELD_ROE_KEY=y
else ifeq ($(CFG_MTK_ROOTFS_ENCRYPTION),y)
CFG_MTK_EFUSE_FIELD_ROE_KEY=y
endif
