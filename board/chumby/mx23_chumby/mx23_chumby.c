// SPDX-License-Identifier: GPL-2.0+
/*
 * Chumby Chumby One falconwing board
 * based on
 * Olimex MX23 Olinuxino board
 *
 * Copyright (C) 2013 Marek Vasut <marex@denx.de>
 */

#include <linux/delay.h>
#include <common.h>
#include <asm/gpio.h>
#include <asm/io.h>
#include <asm/arch/iomux-mx23.h>
#include <asm/arch/imx-regs.h>
#include <asm/arch/clock.h>
#include <asm/arch/sys_proto.h>

DECLARE_GLOBAL_DATA_PTR;

/*
 * LCD panel bringup for the NanoVision NMA35QV65 (320x240 RGB666).
 *
 * Pad settings match the kernel's lcdif_18bit_pins_a exactly:
 * 4mA drive, 3.3V (MXS_VOLTAGE_HIGH), pull disabled.
 *
 * The LCD pins do NOT default to LCD function on this SoC — without
 * explicit muxing, mxsfb programs LCDIF internally but no signals
 * reach the panel (white screen).
 */
#define MUX_CONFIG_LCD		(MXS_PAD_3V3 | MXS_PAD_4MA | MXS_PAD_NOPULL)

static const iomux_cfg_t lcd_pads[] = {
	MX23_PAD_LCD_D00__LCD_D00 | MUX_CONFIG_LCD,
	MX23_PAD_LCD_D01__LCD_D01 | MUX_CONFIG_LCD,
	MX23_PAD_LCD_D02__LCD_D02 | MUX_CONFIG_LCD,
	MX23_PAD_LCD_D03__LCD_D03 | MUX_CONFIG_LCD,
	MX23_PAD_LCD_D04__LCD_D04 | MUX_CONFIG_LCD,
	MX23_PAD_LCD_D05__LCD_D05 | MUX_CONFIG_LCD,
	MX23_PAD_LCD_D06__LCD_D06 | MUX_CONFIG_LCD,
	MX23_PAD_LCD_D07__LCD_D07 | MUX_CONFIG_LCD,
	MX23_PAD_LCD_D08__LCD_D08 | MUX_CONFIG_LCD,
	MX23_PAD_LCD_D09__LCD_D09 | MUX_CONFIG_LCD,
	MX23_PAD_LCD_D10__LCD_D10 | MUX_CONFIG_LCD,
	MX23_PAD_LCD_D11__LCD_D11 | MUX_CONFIG_LCD,
	MX23_PAD_LCD_D12__LCD_D12 | MUX_CONFIG_LCD,
	MX23_PAD_LCD_D13__LCD_D13 | MUX_CONFIG_LCD,
	MX23_PAD_LCD_D14__LCD_D14 | MUX_CONFIG_LCD,
	MX23_PAD_LCD_D15__LCD_D15 | MUX_CONFIG_LCD,
	MX23_PAD_LCD_D16__LCD_D16 | MUX_CONFIG_LCD,
	MX23_PAD_LCD_D17__LCD_D17 | MUX_CONFIG_LCD,
	MX23_PAD_LCD_DOTCK__LCD_DOTCK | MUX_CONFIG_LCD,
	MX23_PAD_LCD_ENABLE__LCD_ENABLE | MUX_CONFIG_LCD,
	MX23_PAD_LCD_HSYNC__LCD_HSYNC | MUX_CONFIG_LCD,
	MX23_PAD_LCD_VSYNC__LCD_VSYNC | MUX_CONFIG_LCD,
	/* additional, as the kernel does */
	MX23_PAD_LCD_RS__LCD_RS | MUX_CONFIG_LCD,
	MX23_PAD_LCD_WR__LCD_WR | MUX_CONFIG_LCD,
	MX23_PAD_LCD_CS__LCD_CS | MUX_CONFIG_LCD,
};

static void mx23_chumby_lcd_setup(void)
{
	mxs_iomux_setup_multiple_pads(lcd_pads, ARRAY_SIZE(lcd_pads));

	/* Panel reset (gpio1.18): pulse low then high.
	 *
	 * The panel requires a real reset edge to exit its default state —
	 * without it, LCDIF programs correctly but nothing reaches the panel.
	 * The kernel's lcd_reset_hog holds this pin high, so a pulse here is
	 * safe and gives the panel a clean start for the u-boot console.
	 */
	mxs_iomux_setup_pad(MX23_PAD_LCD_RESET__GPIO_1_18);
	gpio_direction_output(MX23_PAD_LCD_RESET__GPIO_1_18, 0);
	mdelay(1);
	gpio_direction_output(MX23_PAD_LCD_RESET__GPIO_1_18, 1);

	/* Backlight (PWM2 pad as GPIO): high = lit. */
	mxs_iomux_setup_pad(MX23_PAD_PWM2__GPIO_1_28);
	gpio_direction_output(MX23_PAD_PWM2__GPIO_1_28, 1);
}

/*
 * Functions
 */
int board_early_init_f(void)
{
	/* IO0 clock at 480MHz */
	mxs_set_ioclk(MXC_IOCLK0, 480000);

	/* SSP0 clock at 96MHz */
	mxs_set_sspclk(MXC_SSPCLK0, 96000, 0);

	/* Bring the panel up so the console is visible on it. */
	mx23_chumby_lcd_setup();

	return 0;
}

int dram_init(void)
{
	return mxs_dram_init();
}

int board_init(void)
{
	/* Adress of boot parameters */
	gd->bd->bi_boot_params = PHYS_SDRAM_1 + 0x100;

	return 0;
}


#ifdef CONFIG_CMD_USB
int board_ehci_hcd_init(int port)
{
        /* Enable USB HUB power. */
        gpio_direction_output(MX23_PAD_AUART1_CTS__GPIO_0_26, 1);
	/* Disable USB HUB reset. */
        gpio_direction_output(MX23_PAD_AUART1_TX__GPIO_0_29, 1);
        udelay(100);
        return 0;
}

int board_ehci_hcd_exit(int port)
{
        /* Disable USB HUB power. */
        gpio_direction_output(MX23_PAD_AUART1_CTS__GPIO_0_26, 0);
	/* Enable USB HUB reset. */
        gpio_direction_output(MX23_PAD_AUART1_TX__GPIO_0_29, 0);
        return 0;
}
#endif

#ifdef  CONFIG_CMD_MMC
static int mx23_olx_mmc_cd(int id)
{
        return 1;       /* Card always present */
}

int board_mmc_init(struct bd_info *bis)
{
        return mxsmmc_initialize(bis, 0, NULL, mx23_olx_mmc_cd);
}
#endif
