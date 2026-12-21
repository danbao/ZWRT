# wave600 (WAV654 Gen6B, DC_NONE) — Experimental Package

Standalone experimental OpenWrt kernel module skeleton (`kmod-wave600` -> `wave600_wifi.ko`) for Intel/MaxLinear Wave600 / WAV654 Gen6B (`wrx_600b`, e.g. ZTE ZXHN F7607P).

- **Upstream base:** `mordesku/openwrt-tp-link-ax50` (`target/linux/lantiq/files/drivers/net/wireless/intel/wave600`), commit `660f2c23aa4fd0bda53cce7b69663ab245a4413b` (`GPL-2.0-only`).
- **Build target in ZWRT:** Linux `7.3` with OpenWrt `mac80211` `backports-6.18.67`.
- **Compile status:** Not yet compiled against the full ZWRT SDK/toolchain in this environment; treat as an experimental skeleton pending build and live-hardware verification.

## Changes vs upstream

1. **Decoupled Lantiq GRX500 DCDP (`CONFIG_WAVE600_GRX500_DCDP`, default `n`):**
   - Guarded `<linux/grx500-dcdp.h>`, `<lantiq_dmax.h>`, `struct grx500_dcdp_port`, `grx500_dcdp_*`, `ltq_dma_chan_irq_*`, `.ndo_setup_tc`, and `DC_MODE_0` branches behind `#ifdef CONFIG_WAVE600_GRX500_DCDP`.
   - `wave600_dma_bind_vap()` / `wave600_dma_unbind_vap()` compile as no-ops when DCDP is disabled.
   - Always runs in `DATA_PATH_MODE_DC_NONE` (20-byte software `HOST_DSC` rings).
2. **Gen6B (`wrx_600b`) firmware & ProgModel filenames:**
   - `wave600_fw.h` / `wave600_fw.c` / `wave600_cal.c` switched to `*_gen6b*` names.
   - `wave600_fw.c` selects `host_interface_gen6b.bin` (instead of `*_dc_mode0.bin`) whenever `CONFIG_WAVE600_GRX500_DCDP` is disabled.
3. **Little-endian `host_endianess_mode` fix:**
   - `wave600_dma.c`: changed hardcoded `p.host_endianess_mode = 1` (`HOST_ENDIANESS_MODE_BE`) to `IS_ENABLED(CONFIG_CPU_BIG_ENDIAN) ? 1 : 0` (matching `maxlinear/iwlwav-dev` `mhi_umi.h`: `HOST_ENDIANESS_MODE_LE = 0`, `HOST_ENDIANESS_MODE_BE = 1`).
4. **PCI IDs kept scoped to Gen6 (`0x09d0`):**
   - `0x8086:0x0d5a` is intentionally **not** added here because `iwlwav-dev` maps `0x0d5a` to `WAVE600_D2` (`gen6d2`), not `gen6b` (`0x0910`).
5. **No `AUTOLOAD`:** Load manually (`modprobe wave600_wifi`) during bring-up.

## Required Firmware Files (NOT bundled)

Extract the following files from your own device's OEM firmware and place them in `/lib/firmware/`:

- `ap_ram_gen6b_wrx_600b_real_phy.bin` (1,572,864 B)
- `tx_sender_gen6b.bin` (62,464 B)
- `host_interface_gen6b.bin` (12,288 B — `DC_NONE` variant)
- `rx_handler_gen6b.bin` (16,384 B)
- `ProgModel_gen6b_Common.bin` (56,000 B)
- `ProgModel_gen6b_Ant_Tx.bin` (8,000 B)
- `ProgModel_gen6b_Ant_Rx.bin` (16,000 B)
- `PSD.bin` (contains `chip_id=0x910`, `hw_type=0x61`, `hw_rev=0x45` block on F7607P)
- `cal_wlan0.bin` (1,024 B, **unit-specific** factory calibration — use your own unit's calibration data when available)

## Hardware Bring-Up Checklist (F7607P)

1. Build ZWRT with `CONFIG_PACKAGE_kmod-wave600=m` (first fix any compile errors against `backports-6.18.67` / Linux `7.3`).
2. Before enabling Wi-Fi in DTS, confirm wired-base boot via RAM-loaded `initramfs.itb`, `cat /proc/mtd`, and `lspci -nn` on the target unit.
3. For Stage-2 bring-up in `zx279132-zte-f7607p.dts`, enable `&msi0` and `&pcie0`, handle `FEM_5V_EN` (`gpio2.3` / GPIO 35) and `WLAN_RESET` (`gpio1.9` / GPIO 25), and verify:
   - `SYS_IF_SYSTEM_INFO` (`chip_id`, expected `0x0910` for Gen6B) and `RCU_BOOT` MSPS strap (`SINGLE_PCI` vs `DUAL_PCI`)
   - Whether `wave600_hw.c` `swab32()` on eFuse read matches LE hardware
   - Whether `pci_intx(root, 1)` in `wave600_ipc.c` works cleanly on ZX279132 PCIe (OEM bootargs pass `pcie_pme=nomsi`)
   - Whether `FW6.1.2.77` UMI/SHRAM structures match upstream `wave600` (check against `maxlinear/iwlwav-dev` on any handshake/CMD timeout)
