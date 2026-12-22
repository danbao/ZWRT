# SPDX-License-Identifier: GPL-2.0-only
#
# ZTE ZXHN F7607P (CMCC/CU/CT, ZX279132s Secure Boot, product_vid=15;
# OEM vid=15/37/65/69, F4607P 10G-EPON sibling vid=19):
#  - 512 MiB DDR3, 256 MiB Micron MT29F2G01ABAGDWB SPI-NAND (2 MiB u-boot,
#    env @ 0x180000; -1 MiB shifted relative to G7615/HX5-FM1Pro).
#  - 1x 2.5G RTL8221B lan1 (MDIO0 PHY 1 -> XMAC1/XPCS1/UNI-SerDes1) +
#    3x 1G lan2..lan4 (internal GE PHY 0xb..0xd).
#  - Upstream PON: Semtech GN28L95/GN28L97 on &i2c0 (p0-7/p0-8).
#  - 1x USB 2.0 host (&usb2 @ 0x15008000; &usb3 disabled) + 16-bit LSB-first
#    shift-register LEDs (kmod-leds-zx279133-sr) + 3x GPIO keys (reset/wlan/wps).
#  - Wi-Fi 6: Intel/MaxLinear WAV654 Gen6B on PCIe0 (kmod-wave600, DC_NONE,
#    no AUTOLOAD; user supplies OEM firmware blobs in /lib/firmware/).
#  - XC7A100T FPGA mini-OLT, EFR32MG21 Zigbee/BLE, and Si32192 VoIP are not
#    supported.
#  - NOTE: OEM u-boot enforces RSA Secure Boot on kernel1/kernel2 and is bound
#    per unit. Never flash another unit's u-boot or overwrite oem_kernel1;
#    middle and oem_kernel1 stay read-only (use BootWeb / pure-UBI upgrade).

define Device/zte_f7607p
  $(Device/zte-xgpon-onu-nand-ubi)
  DEVICE_VENDOR := ZTE
  DEVICE_MODEL := ZXHN F7607P
  DEVICE_DTS := zx279132-zte-f7607p
  DEVICE_DTS_CONFIG := conf@132SG
  KERNEL_SIZE := 40960k
  KERNEL_INITRAMFS = kernel-bin | gzip | fit-64bit gzip $$(KDIR)/image-$$(firstword $$(DEVICE_DTS)).dtb with-initrd
  KERNEL = kernel-bin | gzip | fit-64bit gzip $$(KDIR)/image-$$(firstword $$(DEVICE_DTS)).dtb
  DEVICE_PACKAGES += \
	kmod-leds-zx279133-sr \
	uboot-envtools \
	kmod-wave600 \
	wpad-openssl
  # Disjoint from zte,g7615 / zte,hx5-fm1pro to block cross-flashing 3 MiB
  # u-boot layout images onto F7607P's 2 MiB u-boot layout.
  SUPPORTED_DEVICES := zte,f7607p zte,zxhn-f7607p
endef
TARGET_DEVICES += zte_f7607p
