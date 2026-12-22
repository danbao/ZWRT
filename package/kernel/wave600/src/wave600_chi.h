/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Intel / MaxLinear Wave600 (WAV654) Shared RAM (SHRAM) & CHI Definitions
 */

#ifndef __WAVE600_CHI_H__
#define __WAVE600_CHI_H__

#include <linux/types.h>

#define WAVE600_CHI_MAGIC                   0xBEADFEED
#define WAVE600_HOST_EXTENSION_MAGIC        0xBEADFEED

#define WAVE600_CHI_EXT_ID_CARD_CFG         9
#define WAVE600_CHI_EXT_ID_STATS_MANAGER    7

/* Band configuration */
#define WAVE600_BAND_CFG_SINGLE_BAND        0
#define WAVE600_BAND_CFG_DUAL_BAND          1

/* PCIe configuration */
#define WAVE600_PCI_CFG_SINGLE_PCI          0
#define WAVE600_PCI_CFG_DUAL_PCI            1

struct wave600_chi_area_desc {
	u32 ind_start_offset;
	u32 ind_num_elements;
	u32 req_start_offset;
	u32 req_num_elements;
} __packed;

struct wave600_chi_ring {
	u32 in_counter_addr;
	u32 in_status_addr;
	u32 out_counter_addr;
	u32 out_status_addr;
	u32 in_counter_addr_be;
	u32 out_freed_counter_addr_be;
} __packed;

struct wave600_chi_rd_pool {
	u32 pool_base_addr;
	u32 rd_size;
	u32 payload_offset;
	u32 bd_index_offset;
	u32 num_rds;
	u32 num_mgt_rds;
	u32 first_mgmt_rd_index;
} __packed;

struct wave600_chi_pd_pool {
	u32 pool_base_addr;
	u32 data_pd_pool_offset;
	u32 pd_size;
	u32 payload_offset;
	u32 next_pd_offset;
	u32 next_pd_mask;
	u32 max_num_pds;
} __packed;

struct wave600_chi_basic {
	struct wave600_chi_area_desc fifo_q;
	struct wave600_chi_area_desc dat;
	struct wave600_chi_area_desc man;
	struct wave600_chi_area_desc dbg;
	struct wave600_chi_area_desc bss;
	struct wave600_chi_ring tx_ring;
	struct wave600_chi_ring rx_ring;
	struct wave600_chi_ring mang_tx_ring;
	struct wave600_chi_ring mang_rx_ring;
	struct wave600_chi_rd_pool rd_pool;
	struct wave600_chi_pd_pool pd_pool;
	u32 magic; /* Written by ARC firmware when ready (0xBEADFEED at 0x0e8 on Gen6B) */
} __packed;

struct wave600_chi_ext_header {
	u32 magic;
	u32 id;
	u32 size;
} __packed;

struct wave600_chi_calibr_ext {
	struct wave600_chi_ext_header header;
	u32 desc_location;
	u32 buf_requested_size;
	u32 psd_progmodel_addr;
} __packed;

struct wave600_chi_mips_control_ext {
	struct wave600_chi_ext_header header;
	u32 desc_location;
} __packed;

struct wave600_chi_logger_ext {
	struct wave600_chi_ext_header header;
	u32 buf_desc_location;
	u32 num_buf_descs;
} __packed;

struct wave600_chi_fw_caps_stas_ext {
	struct wave600_chi_ext_header header;
	u32 num_stations;
} __packed;

struct wave600_chi_fw_caps_vaps_ext {
	struct wave600_chi_ext_header header;
	u32 num_vaps;
} __packed;

struct wave600_chi_logger_buf_info {
	u32 size;
	u32 num_buffers;
	u32 buf_pool_addr;
} __packed;

struct wave600_chi_logger_buf_info_ext {
	struct wave600_chi_ext_header header;
	struct wave600_chi_logger_buf_info lm_buf_info;
	struct wave600_chi_logger_buf_info um_buf_info;
} __packed;

struct wave600_chi_stats_mgr_ext {
	struct wave600_chi_ext_header header;
	u32 stats_data_size;
	u32 stats_table_size;
	u32 type_table_list[16];
} __packed;

struct wave600_chi_frag_ring_ext {
	struct wave600_chi_ext_header header;
	u32 frag_ring_addr;
	u32 frag_ring_num_entries;
} __packed;

struct wave600_chi_logger_rd_ext {
	struct wave600_chi_ext_header header;
	u16 first_rd_index;
	u16 num_rds;
} __packed;

struct wave600_chi_debug_ext {
	struct wave600_chi_ext_header header;
	u32 core0_info;
	u32 core1_info;
	u32 core2_info;
} __packed;

struct wave600_chi_card_cfg_data {
	u32 band_cfg;        /* 0x1 - dual band (SHRAM 0x1a4) */
	u32 pcie_cfg;        /* 0x0 - single PCIe (SHRAM 0x1a8) */
	u32 platform_type;   /* 0x0 - real ASIC (SHRAM 0x1ac) */
	u32 b0_dummy_vap_id; /* LM0 (2.4 GHz) global 16..31 reserved/dummy VAP (SHRAM 0x1b0) */
	u32 b1_dummy_vap_id; /* LM1 (5 GHz)   global  0..15 reserved/dummy VAP (SHRAM 0x1b4) */
} __packed;

struct wave600_chi_card_cfg_ext {
	struct wave600_chi_ext_header header;
	struct wave600_chi_card_cfg_data data;
} __packed;

struct wave600_chi_area {
	struct wave600_chi_basic basic;
	struct wave600_chi_calibr_ext calibr_ext;
	struct wave600_chi_mips_control_ext mips_control_ext;
	struct wave600_chi_logger_ext logger_ext;
	struct wave600_chi_fw_caps_stas_ext fw_caps_stas_ext;
	struct wave600_chi_fw_caps_vaps_ext fw_caps_vaps_ext;
	struct wave600_chi_logger_buf_info_ext logger_buf_info_ext;
	struct wave600_chi_frag_ring_ext frag_ring_ext;
	struct wave600_chi_debug_ext debug_ext;
	struct wave600_chi_card_cfg_ext card_cfg_ext;
	struct wave600_chi_stats_mgr_ext stats_mgr_ext; /* Not populated by Gen6B FW6.1.2.77 */
} __packed;

#endif /* __WAVE600_CHI_H__ */
