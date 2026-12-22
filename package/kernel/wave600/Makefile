# SPDX-License-Identifier: GPL-2.0-only
#
# Experimental standalone Intel/MaxLinear Wave600 (WAV654) Gen6B driver package.
# Derived from mordesku/openwrt-tp-link-ax50 (commit 660f2c23), decoupled from
# Lantiq GRX500 DCDP (defaults to pure software rings / DATA_PATH_MODE_DC_NONE),
# switched to Gen6B (wrx_600b) firmware filenames, and fixed host_endianess_mode
# for little-endian hosts (e.g. ARM64 ZX279132/ZX279133).

include $(TOPDIR)/rules.mk

PKG_NAME:=wave600
PKG_RELEASE:=1
PKG_LICENSE:=GPL-2.0-only
PKG_FLAGS:=nonshared

STAMP_CONFIGURED_DEPENDS := $(STAGING_DIR)/usr/include/mac80211-backport/backport/autoconf.h

include $(INCLUDE_DIR)/kernel.mk
include $(INCLUDE_DIR)/package.mk

define KernelPackage/wave600
  SUBMENU:=Wireless Drivers
  TITLE:=Intel/MaxLinear WAV654 Gen6B experimental driver (DC_NONE)
  DEPENDS:=@PCI_SUPPORT +kmod-cfg80211 +@DRIVER_11N_SUPPORT +@DRIVER_11AC_SUPPORT +@DRIVER_11AX_SUPPORT
  FILES:=$(PKG_BUILD_DIR)/wave600_wifi.ko
  # Intentionally omit AUTOLOAD while bring-up is experimental; load manually
  # via `modprobe wave600_wifi` after staging firmware blobs in /lib/firmware/.
endef

define KernelPackage/wave600/description
  Experimental standalone Intel/MaxLinear Wave600 (WAV654) 802.11ax driver
  adapted for Gen6B (wrx_600b) firmware using pure software descriptor rings
  (DATA_PATH_MODE_DC_NONE) without Lantiq GRX500 DirectConnect dependencies.
  Firmware blobs are NOT bundled; see package/kernel/wave600/README.md.
endef

NOSTDINC_FLAGS := \
	$(KERNEL_NOSTDINC_FLAGS) \
	-I$(PKG_BUILD_DIR) \
	-I$(STAGING_DIR)/usr/include/mac80211-backport \
	-I$(STAGING_DIR)/usr/include/mac80211-backport/uapi \
	-I$(STAGING_DIR)/usr/include/mac80211 \
	-I$(STAGING_DIR)/usr/include/mac80211/uapi \
	-include backport/autoconf.h \
	-include backport/backport.h

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/* $(PKG_BUILD_DIR)/
endef

define Build/Compile
	+$(KERNEL_MAKE) $(PKG_JOBS) \
		M="$(PKG_BUILD_DIR)" \
		NOSTDINC_FLAGS="$(NOSTDINC_FLAGS)" \
		CONFIG_WAVE600_WIFI=m \
		modules
endef

$(eval $(call KernelPackage,wave600))
