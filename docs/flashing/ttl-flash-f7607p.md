# ZTE ZXHN F7607P（`ZX279132`）引导、分区保护与 WAV654 无线启用说明

- **适用机型**：ZTE ZXHN F7607P（`product_vid=15`，`project-132SG`；同家族参考 `vid=15/37/65/69`，F4607P 为 10G-EPON 姐妹机型 `vid=19`）— **🟡 部分可用**
- **Target Profile**：`zte_f7607p`
- **硬件规格**：**`ZX279132s`**（四核 Cortex-A53 @ 1.1 GHz，RSA Secure Boot）、512 MiB DDR3（无 WOE 预留）、256 MiB Micron `MT29F2G01ABAGDWB` SPI-NAND、Semtech `GN28L95/GN28L97` 上行 PON（`&i2c0`）、1× 2.5G (`RTL8221B` @ `mdio0` addr `1`) + 3× 1G (`lan2..lan4`)、1× USB 2.0 Host（`&usb2`，`&usb3` 已禁用）、Intel/MaxLinear **WAV654 Gen6B** Wi-Fi 6（`PCIe0`，`kmod-wave600`）、16-bit 串行移位寄存器 LED 与 3× GPIO 按键（`reset`/`wlan`/`wps`）。
- **未适配 / 暂不支持硬件**：XC7A100T FPGA mini-OLT 从光口、EFR32MG21 Zigbee/BLE、Si32192 VoIP（POTS）。

---

## 一、固件产物

| 用途 | 文件名 |
| :--- | :--- |
| **内存引导测试包**（64-bit FIT `conf@132SG`） | `zwrt-zte-zx279132-zte_f7607p-initramfs.itb` |
| **持久化升级包**（pure-UBI `kernel` + `rootfs` 卷，BootWeb / 未验签加载器） | `zwrt-zte-zx279132-zte_f7607p-squashfs-sysupgrade.bin` |

> [!CAUTION]
> **RSA Secure Boot 与 `2 MiB` `u-boot` 分区警示**
> 1. F7607P 原厂 `u-boot` 对 `kernel1`/`kernel2` 强制执行 **RSA 安全启动验签**，且密钥与单机绑定，**严禁将其他机器的 `u-boot` 或未验签的 `sysupgrade.bin` 直接写入原厂 `kernel1`（`oem_kernel1`）分区**。
> 2. 与 `G7615` / `HX5-FM1Pro`（`3 MiB` `u-boot`）相比，F7607P 全盘分区偏移整体 **前移 `-1 MiB`**（`u-boot` 为 `2 MiB`，环境变量位于 `0x180000`）。本机型 `SUPPORTED_DEVICES` 与 `zte,g7615` / `zte,hx5-fm1pro` 严格互斥，切勿强制跨机型刷写。

---

## 二、原厂与 ZWRT 分区表（`256 MiB` SPI-NAND）

| 分区名 | 偏移 | 大小 | ZWRT 权限 | 说明 |
| :--- | :--- | :--- | :--- | :--- |
| `u-boot` | `0x00000000` | `2 MiB` | `read-only` | 原厂引导与 `env`（`0x180000`，仅配置只读 `fw_printenv`） |
| `others` | `0x00200000` | `2 MiB` | `read-only` | 原厂保护区 |
| `parameter tags` | `0x00400000` | `2 MiB` | `read-only` | 单机 SN / MAC / LOID / 光校准参数 |
| `wlan` | `0x00600000` | `2 MiB` | `read-only` | WAV654 单机无线校准（`cal_wlan0.bin`） |
| `usercfg` | `0x00800000` | `8 MiB` | `read-only` | 原厂用户配置 |
| `middle` | `0x01000000` | `6 MiB` | `read-only` | 保留原厂中间件 / BootWeb 区域（DTS 强制只读保护） |
| `oem_kernel1` | `0x01600000` | `40 MiB` | `read-only` | 原厂 RSA 签名系统槽（严禁擦写） |
| `ubi` | `0x03e00000` | `193 MiB` | `RW` (`linux,ubi`) | ZWRT `kernel` + `rootfs` + `rootfs_data` 卷 |
| `bbt_reserved` | `0x0ff00000` | `1 MiB` | `read-only` | NAND 尾部坏块表保留区 |

*(注：部分批次尾部无 `bbt_reserved`，刷写或备份前请务必以实机 `cat /proc/mtd` 为准。)*

---

## 三、备份与引导方式

### 1. 必做原厂全分区备份

在执行任何写操作前，先通过原厂 Shell 或 RAM 引导的 `initramfs.itb` 备份所有只读/校准分区到电脑离线保存：

```sh
for p in 0 1 2 3 4 5 6; do
  dd if="/dev/mtd${p}" of="/tmp/mtd${p}.bin" bs=131072
done
```

### 2. 引导路径

- **路径 A · BootWeb 引导（免改原厂 `u-boot` / `oem_kernel1`）**：
  - 本仓库 `zte_f7607p` DTS 将 `middle` 与 `oem_kernel1` 均设为 `read-only;`，仅使用 `ubi`（`0x03e00000..0x0ff00000`）运行 ZWRT `kernel` 与 `rootfs` 卷，原厂签名槽完整保留，可经 BootWeb 随时切回原厂系统。
  - 进入 ZWRT 后可直接通过 LuCI 或 `sysupgrade -n zwrt-zte-zx279132-zte_f7607p-squashfs-sysupgrade.bin` 升级（`platform.sh` 通用 pure-UBI 分支自动识别并更新 `ubi` 内的 `kernel` 与 `rootfs` 卷）。
- **路径 B · 3.3V UART-TTL + TFTP 内存测试（不写闪存）**：
  - 串口参数 `115200 8N1`，**仅接 `TX`/`RX`/`GND`，严禁接 `VCC`**。
  - 在 U-Boot 命令行单次内存启动 `initramfs.itb`（**不要执行 `saveenv`**）：
    ```text
    setenv ipaddr 192.168.1.1
    setenv serverip 192.168.1.100
    setenv initrd_high 0x8f800000
    tftpboot 0x88000000 zwrt-zte-zx279132-zte_f7607p-initramfs.itb
    bootm 0x88000000#conf@132SG
    ```

---

## 四、WAV654 Gen6B (`kmod-wave600`) Wi-Fi 6 固件提取与启用

出于开源合规要求，镜像**不内置**任何闭源无线固件。`kmod-wave600` 已随 `zte_f7607p` 默认安装，但故意不启用 `AUTOLOAD`。

1. 从**本机原厂备份**中提取以下 9 个文件并放置到 `/lib/firmware/`（详见 `package/kernel/wave600/README.md`）：
   - `ap_ram_gen6b_wrx_600b_real_phy.bin`
   - `tx_sender_gen6b.bin`
   - `host_interface_gen6b.bin`（`DC_NONE` 版）
   - `rx_handler_gen6b.bin`
   - `ProgModel_gen6b_Common.bin`
   - `ProgModel_gen6b_Ant_Tx.bin`
   - `ProgModel_gen6b_Ant_Rx.bin`
   - `PSD.bin`
   - `cal_wlan0.bin`（本机原厂 `wlan` 分区单机校准，请勿混用他机文件）
2. 手动加载驱动并拉起无线：
   ```sh
   modprobe wave600_wifi
   wifi config
   wifi up
   ```
   确认 `dmesg` 输出 `Gen6B FW6.1: masked unhandled UM HW_EVENTS2A bit 5 (0x6a901666 -> 0x6a901646)`。
3. （可选）确认工作稳定后，可在 `/etc/modules.d/99-wave600` 写入 `wave600_wifi` 实现开机自启。
4. 推荐配置：2.4 GHz `HE20`（信道 6），5 GHz **`HE80`**（信道 40）。`HE160` 信道 36 可能触发 CAC 终止并自动恢复，暂不建议作为日常配置。

---

## 五、实测状态与已知限制

| 模块 | 状态 | 说明 |
| :--- | :--- | :--- |
| 启动 / `ubi` 持久化 / `fw_printenv` | 已验证 | `u-boot`/`parameter tags`/`wlan`/`middle`/`oem_kernel1`/`bbt_reserved` 只读保护；`0x180000` 只读 env 正常 |
| 有线千兆 `lan2..lan4` / USB 2.0 | 已验证 | 内置 GE PHY、`&usb2` Host 正常，`&usb3` 已禁用 |
| 前面板 16-bit 移位 LED 与 3 按键 | 已验证 | `LE`/`OE` 极性已实机修正；`reset`/`wlan`/`wps` 按键正常；`green:wlan` 由通用 hotplug 绑定 `wave600` AP |
| WAV654 Gen6B Wi-Fi 6 (`kmod-wave600`) | 已验证（需自备固件） | 双频 AP、`wifi down/up` 循环、客户端长流量压测通过；`EV2A bit 5` 已屏蔽消除 `line=541` 断言 |
| `lan1` 2.5G 对端协商 / 真实 OLT 光纤 | 待实测 | BOSA 只读 `GN28L96` 识别及 Wave600 CIS 误写拦截已就绪；`zte,keep-p2-3-gpio` 保护外部 PLL 复位 |
| FPGA mini-OLT / Zigbee / VoIP | 未适配 | XC7A100T、EFR32MG21、Si32192 暂未纳入驱动支持 |
