// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright 2018 NXP
 * Copyright 2024 MYiR
 *
 * Board file for MYiR MYS-8MMX V2.0 (i.MX8MM DDR4)
 */
#include <common.h>
#include <env.h>
#include <init.h>
#include <miiphy.h>
#include <asm/global_data.h>
#include <asm/io.h>
#include <asm/mach-imx/iomux-v3.h>
#include <asm/arch/imx8mm_pins.h>
#include <asm/arch/clock.h>
#include <asm/arch/imx-regs.h>
#include <asm/arch/sys_proto.h>
#include <asm/mach-imx/gpio.h>

DECLARE_GLOBAL_DATA_PTR;

#define UART_PAD_CTRL	(PAD_CTL_DSE6 | PAD_CTL_FSEL1)
#define WDOG_PAD_CTRL	(PAD_CTL_DSE6 | PAD_CTL_ODE | PAD_CTL_PUE | PAD_CTL_PE)

static iomux_v3_cfg_t const uart_pads[] = {
	IMX8MM_PAD_UART2_RXD_UART2_RX | MUX_PAD_CTRL(UART_PAD_CTRL),
	IMX8MM_PAD_UART2_TXD_UART2_TX | MUX_PAD_CTRL(UART_PAD_CTRL),
};

static iomux_v3_cfg_t const wdog_pads[] = {
	IMX8MM_PAD_GPIO1_IO02_WDOG1_WDOG_B  | MUX_PAD_CTRL(WDOG_PAD_CTRL),
};

#if IS_ENABLED(CONFIG_FEC_MXC)
static int setup_fec(void)
{
	struct iomuxc_gpr_base_regs *gpr =
		(struct iomuxc_gpr_base_regs *)IOMUXC_GPR_BASE_ADDR;

	/*
	 * Drive ENET1_TX_CLK from the internal 125 MHz ANATOP REF_CLK1 rather
	 * than from an external source: clearing GPR1[13] selects the internal
	 * clock. Without this the MAC has no TX clock and RGMII never comes up,
	 * even though MDIO (which runs off the IPG clock) answers fine.
	 */
	clrsetbits_le32(&gpr->gpr[1], IOMUXC_GPR_GPR1_GPR_ENET1_TX_CLK_SEL, 0);

	return set_clk_enet(ENET_125MHZ);
}

int board_phy_config(struct phy_device *phydev)
{
	/*
	 * Deliberately no register pokes here. MYiR's board file (and the NXP
	 * EVK it was copied from) writes 0x1d/0x1e "rgmii rxc skew" values --
	 * those are Atheros AR8031 registers, which is what the EVK fits. This
	 * board has a Motorcomm YT8531S, where that pair is not the same
	 * register window, so replicating them would be cargo-culting.
	 */
	if (phydev->drv->config)
		return phydev->drv->config(phydev);

	return 0;
}
#endif

int board_early_init_f(void)
{
	struct wdog_regs *wdog = (struct wdog_regs *)WDOG1_BASE_ADDR;

	imx_iomux_v3_setup_multiple_pads(wdog_pads, ARRAY_SIZE(wdog_pads));
	set_wdog_reset(wdog);

	imx_iomux_v3_setup_multiple_pads(uart_pads, ARRAY_SIZE(uart_pads));
	init_uart_clk(1);

	return 0;
}

int board_init(void)
{
#if IS_ENABLED(CONFIG_FEC_MXC)
	setup_fec();
#endif

	return 0;
}

int board_late_init(void)
{
	if (IS_ENABLED(CONFIG_ENV_VARS_UBOOT_RUNTIME_CONFIG)) {
		env_set("board_name", "MYS-8MMX");
		env_set("board_rev", "V2.0");
	}

	return 0;
}
