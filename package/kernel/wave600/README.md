# wave600 (WAV654 Gen6B, DC_NONE)

Standalone OpenWrt kernel module package (`kmod-wave600` -> `wave600_wifi.ko`) for Intel/MaxLinear Wave600 / WAV654 Gen6B (`wrx_600b`, PCI ID `0x8086:0x09d0` / `0x1bef:0x09d0`, e.g. ZTE ZXHN F7607P).

- **Upstream base:** `mordesku/openwrt-tp-link-ax50` (`target/linux/lantiq/files/drivers/net/wireless/intel/wave600`), commit `660f2c23aa4fd0bda53cce7b69663ab245a4413b` (`GPL-2.0-only`).
- **Build target in ZWRT:** Linux `7.3.10` with OpenWrt `mac80211` `backports-6.18.67`.
- **Verification status:** Tested on live ZTE ZXHN F7607P hardware (Linux `7.3.9` with the identical driver source tree) across 2.4 GHz `HE20` and 5 GHz `HE80` AP operation, repeated `wifi down/up` cycles, and sustained client throughput. Built against Linux `7.3.10` with zero warnings and zero errors.

## Key Adaptations vs Upstream

1. **Decoupled Lantiq GRX500 DCDP (`CONFIG_WAVE600_GRX500_DCDP`, default `n`):**
   - Guarded `<linux/grx500-dcdp.h>`, `<lantiq_dmax.h>`, `grx500_dcdp_*`, `ltq_dma_chan_irq_*`, `.ndo_setup_tc`, and `DC_MODE_0` branches behind `#ifdef CONFIG_WAVE600_GRX500_DCDP`.
   - Always runs in `DATA_PATH_MODE_DC_NONE` (20-byte software `HOST_DSC` rings).
2. **Gen6B (`wrx_600b`) firmware & ProgModel filenames:**
   - Switched to `*_gen6b*` firmware and ProgModel names (`host_interface_gen6b.bin` for `DC_NONE`).
3. **ARM64 / little-endian & Linux `7.3` backports compatibility:**
   - Fixed `host_endianess_mode` to `IS_ENABLED(CONFIG_CPU_BIG_ENDIAN) ? 1 : 0` (matching `maxlinear/iwlwav-dev` `mhi_umi.h`).
   - Updated cfg80211/backports-6.18 API signatures and added `mmiowb()` -> `wmb()` fallback for Linux `6.13+`.
   - Kept PCI IDs scoped to Gen6 (`0x09d0`).
4. **Gen6B FW6.1 stability & data-path fixes:**
   - Added FW6.1 56-byte `SET_TPC_CONFIG` layout, per-antenna TPC calibration, `beacon_lock` serialization, RX ring prefill, and recovery retry guards.
   - Masked unhandled `EMERALD_ENV_UM HW_EVENTS2A_INT_EN` (`0x00220250`) `BIT(5)` (`0x6a901666 -> 0x6a901646`) in `wave600_dma_data_path_start()` to prevent intermittent FW6.1 unhandled-IRQ assertions (`core=2, file=20, group=4, line=541`). Live captures confirmed bit 5 is a transient self-clearing status signal.
5. **No `AUTOLOAD` / no `DEFAULT:=y`:**
   - Firmware blobs are NOT bundled in ZWRT. After extracting the blobs below into `/lib/firmware/`, load manually via `modprobe wave600_wifi` (or add `wave600_wifi` to `/etc/modules.d/`).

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
- `cal_wlan0.bin` (1,024 B, **unit-specific** factory calibration — use your own unit's calibration data from OEM `wlan` partition when available)

## Companion Hotplug Scripts

- `target/linux/zte/zx279133/base-files/etc/hotplug.d/ieee80211/09-zte-wave600-mac`: derives unique locally administered dual-band MACs (`macaddr_base`) from factory tags and seeds initial `CN` / `HE20 ch 6` / `HE80 ch 40` defaults.
- `target/linux/zte/zx279133/base-files/etc/hotplug.d/net/25-zte-wlan-led`: board-agnostic `netdev` LED binding for `green:wlan` on `wave600` AP netdevs (respects `/var/run/zte-leds-muted` and explicit UCI `system` LED overrides).

## Known Limitations

- 5 GHz `HE160` on channel 36 can trigger a DFS/CAC abort (`0x0412`) followed by automatic driver recovery; `HE80` (e.g. channel 40) is recommended for daily use.
- No Lantiq DirectConnect/WOE hardware offload (`DC_NONE` pure software descriptor rings).
- Unit-specific `cal_wlan0.bin` and firmware blobs must be supplied locally by the user.
