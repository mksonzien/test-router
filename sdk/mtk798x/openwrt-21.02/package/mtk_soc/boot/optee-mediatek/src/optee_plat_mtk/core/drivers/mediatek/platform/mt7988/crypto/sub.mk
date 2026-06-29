CFG_MTK_CRYPTO_HAVE_SRC ?= n
ifeq ($(CFG_MTK_CRYPTO_HAVE_SRC),n)
CRYPTO_LIB=core/drivers/mediatek/platform/$(PLATFORM_FLAVOR)/crypto/release/libcrypto.a
ifneq ($(wildcard $(CRYPTO_LIB)),)
LDADD += $(CRYPTO_LIB)
else
srcs-y += ../../../common/crypto/crypto_stubs.c
endif
endif
