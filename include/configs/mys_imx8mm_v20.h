/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Copyright 2019 NXP
 * Copyright 2024 MYiR
 *
 * Configuration for MYiR MYS-8MMX V2.0 (i.MX8MM DDR4)
 */

#ifndef __MYS_IMX8MM_V20_H
#define __MYS_IMX8MM_V20_H

#include <linux/sizes.h>
#include <linux/stringify.h>
#include <asm/arch/imx-regs.h>
#include "imx_env.h"

#define UBOOT_ITB_OFFSET			0x57C00
#define FSPI_CONF_BLOCK_SIZE		0x1000
#define UBOOT_ITB_OFFSET_FSPI  \
	(UBOOT_ITB_OFFSET + FSPI_CONF_BLOCK_SIZE)
#ifdef CONFIG_FSPI_CONF_HEADER
#define CFG_SYS_UBOOT_BASE  \
	(QSPI0_AMBA_BASE + UBOOT_ITB_OFFSET_FSPI)
#else
#define CFG_SYS_UBOOT_BASE	\
	(QSPI0_AMBA_BASE + CONFIG_SYS_MMCSD_RAW_MODE_U_BOOT_SECTOR * 512)
#endif

#ifdef CONFIG_SPL_BUILD
#define CFG_MALLOC_F_ADDR		0x930000
#endif

#ifdef CONFIG_DISTRO_DEFAULTS
#define BOOT_TARGET_DEVICES(func) \
	func(MMC, mmc, 1) \
	func(MMC, mmc, 2)

#include <config_distro_bootcmd.h>
#else
#define BOOTENV
#endif

#define CFG_MFG_ENV_SETTINGS \
	CFG_MFG_ENV_SETTINGS_DEFAULT \
	"initrd_addr=0x43800000\0" \
	"initrd_high=0xffffffffffffffff\0" \
	"emmc_dev=2\0"\
	"sd_dev=1\0" \

/*
 * Initial environment variables
 *
 * fbfont: the LT8912 only accepts 480P/720P/1080P on its DSI side (datasheet
 * 5.1), so the framebuffer is always a standard format downscaled to the
 * 1024x600 LVDS panel. At the 720p input the kernel's default 8x16 font gives a
 * 160x45 console, which is small on 7". SUN12x22 gives 106x32; TER16x32 gives
 * 80x22. Change with "setenv fbfont ..." or drop it from mmcargs for the
 * default. The fonts must also be built into the kernel -- see
 * meta-myir-imx/recipes-kernel/linux/files/mys-8mmx.cfg.
 *
 * fecmac: this board's OTP MAC fuses are blank, so the FEC driver otherwise
 * generates a fresh random MAC on every boot ("Invalid MAC address:
 * 00:00:00:00:00:00" / "Using random MAC address: ..."), which breaks DHCP
 * leases and anything keyed on the address. fec.macaddr= is checked before both
 * the device tree and the fuses (fec_main.c, "1) module parameter via kernel
 * command line"), so a bootarg wins outright.
 *
 * 0x02 in the first octet marks a locally administered address, which is the
 * correct choice when there is no assigned OUI -- it cannot collide with a real
 * vendor. "4d 59" is "MY" in ASCII, with 01 as the board index.
 *
 * NOTE: this is a fixed address, so every board flashed with this image shares
 * it. Change "fecmac" per board ("setenv fecmac ...; saveenv") if more than one
 * is on the same network. The permanent fix is programming the OTP fuses; a
 * middle option is deriving the low bytes from the SoC unique ID in
 * efuse@30350000/unique-id@4, which u-boot can read.
 *
 * regdom: the AP6256's firmware boots with the NVRAM's default country code, which
 * is US-like. brcmfmac then builds its channel list from what firmware reports, so
 * 2.4 GHz channels 12/13 come up "(disabled)" and the 5 GHz DFS rows carry no real
 * power or CAC limits, even though the driver's own regdomain (brcmf_regdom,
 * reported by "iw reg get" as country 99) allows 5150-5350 and 5470-5850.
 *
 * Setting a domain pushes the code into firmware via brcmfmac's reg_notifier,
 * which finishes with brcmf_setup_wiphybands() to rebuild the channel list. This
 * chip is BRCM_CC_4345_CHIP_ID, listed in brmcf_use_iso3166_ccode_fallback(), so
 * with no platform country table the ISO-3166 code is passed straight through --
 * no mapping table needed.
 *
 * Done as a bootarg rather than "iw reg set", which does not survive a reboot, and
 * rather than wpa_supplicant's country=, which only applies once that daemon runs.
 * cfg80211 is built as a module here, but modname.param= on the kernel command line
 * is still applied when the module loads.
 *
 * This is a COMPLIANCE setting and must match where the board physically is.
 * Change it with "setenv regdom XX; saveenv" -- do not carry PL to another region.
 *
 * fbconsole: passing a second console= puts printk on the LVDS panel as well as
 * the serial port. The kernel writes to every console= given; the LAST one becomes
 * /dev/console, so serial stays primary for systemd's console-getty and for
 * anything scripted. A login prompt on the panel does not depend on this -- that
 * comes from getty@tty1 on fbcon, which systemd starts because tty1 exists.
 * Remove fbconsole from mmcargs to go back to boot messages on serial only.
 */
#define CFG_EXTRA_ENV_SETTINGS		\
	CFG_MFG_ENV_SETTINGS \
	BOOTENV \
	"scriptaddr=0x43500000\0" \
	"kernel_addr_r=" __stringify(CONFIG_SYS_LOAD_ADDR) "\0" \
	"image=Image\0" \
	"console=ttymxc1,115200\0" \
	"fbconsole=tty1\0" \
	"fdt_addr_r=0x43000000\0"			\
	"fdt_addr=0x43000000\0"			\
	"fdt_high=0xffffffffffffffff\0"		\
	"fdtfile=" CONFIG_DEFAULT_FDT_FILE "\0" \
	"mmcdev="__stringify(CONFIG_SYS_MMC_ENV_DEV)"\0" \
	"mmcpart=1\0" \
	"mmcroot=/dev/mmcblk1p2 rootwait rw\0" \
	"mmcautodetect=yes\0" \
	"fbfont=TER16x32\0" \
	"fecmac=0x02,0x00,0x00,0x4d,0x59,0x01\0" \
	"regdom=PL\0" \
	"mmcargs=setenv bootargs console=${fbconsole} console=${console}" \
		" root=${mmcroot}" \
		" fbcon=font:${fbfont},logo-count:1" \
		" fec.macaddr=${fecmac}" \
		" cfg80211.ieee80211_regdom=${regdom}\0 " \
	"loadimage=fatload mmc ${mmcdev}:${mmcpart} ${loadaddr} ${image}\0" \
	"loadfdt=fatload mmc ${mmcdev}:${mmcpart} ${fdt_addr_r} ${fdtfile}\0" \
	"mmcboot=echo Booting from mmc ...; " \
		"run mmcargs; " \
		"if run loadfdt; then " \
			"booti ${loadaddr} - ${fdt_addr_r}; " \
		"else " \
			"echo WARN: Cannot load the DT; " \
		"fi;\0" \
	"bsp_bootcmd=echo Running BSP bootcmd ...; " \
		"mmc dev ${mmcdev}; if mmc rescan; then " \
		   "if run loadimage; then " \
			   "run mmcboot; " \
		   "else echo WARN: Cannot load kernel image; " \
		   "fi; " \
	   "fi;"

/* Link Definitions */

#define CFG_SYS_INIT_RAM_ADDR        0x40000000
#define CFG_SYS_INIT_RAM_SIZE        0x200000

#define CFG_SYS_SDRAM_BASE           0x40000000
#define PHYS_SDRAM                      0x40000000
#define PHYS_SDRAM_SIZE			0x80000000 /* 2GB DDR */

#define CFG_MXC_UART_BASE		UART_BASE_ADDR(2)

#define CFG_SYS_FSL_USDHC_NUM	2
#define CFG_SYS_FSL_ESDHC_ADDR	0

#endif
