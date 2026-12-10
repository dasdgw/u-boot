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
#include <command.h>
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
 * Knob and front-button input.
 *
 * Pin map per the kernel dts (imx23-chumby.dts):
 *   knob quadrature:  GPIO2.7 (A, MSB) / GPIO2.8 (B), gray encoding
 *   buttons (active low, pull-ups):
 *     GPIO0.23 DOWN   GPIO0.24 UP    GPIO0.25 RIGHT
 *     GPIO1.30 BEND/ENTER             GPIO2.28 LEFT
 *
 * The pads do not default to GPIO function, so mux them here with
 * pull-ups enabled (floating button pins then read inactive-high).
 * Per the iFixit teardown only two physical pushbuttons exist, so some
 * button pins may be unconnected — pull-ups keep them quiet.
 *
 * Polling only: no interrupt framework needed at this fidelity.
 */
#define MUX_CONFIG_INPUT	(MXS_PAD_4MA | MXS_PAD_3V3 | MXS_PAD_PULLUP)

#define GPIO_KNOB_A		MX23_PAD_ROTARYA__GPIO_2_7
#define GPIO_KNOB_B		MX23_PAD_ROTARYB__GPIO_2_8
#define GPIO_BTN_DOWN		MX23_PAD_GPMI_WPN__GPIO_0_23
#define GPIO_BTN_UP		MX23_PAD_GPMI_WRN__GPIO_0_24
#define GPIO_BTN_RIGHT		MX23_PAD_GPMI_RDN__GPIO_0_25
#define GPIO_BTN_BEND		MX23_PAD_PWM4__GPIO_1_30
#define GPIO_BTN_LEFT		MX23_PAD_GPMI_CE0N__GPIO_2_28

static const iomux_cfg_t input_pads[] = {
	GPIO_KNOB_A | MUX_CONFIG_INPUT,
	GPIO_KNOB_B | MUX_CONFIG_INPUT,
	GPIO_BTN_DOWN | MUX_CONFIG_INPUT,
	GPIO_BTN_UP | MUX_CONFIG_INPUT,
	GPIO_BTN_RIGHT | MUX_CONFIG_INPUT,
	GPIO_BTN_BEND | MUX_CONFIG_INPUT,
	GPIO_BTN_LEFT | MUX_CONFIG_INPUT,
};

/*
 * Debounce: a transition is accepted only after DEBOUNCE_SAMPLES
 * consecutive identical raw samples. Sample period DEBOUNCE_MS.
 */
#define DEBOUNCE_MS		5
#define DEBOUNCE_SAMPLES	4

struct chumby_input {
	int stable;   /* last accepted raw level */
	int raw;      /* current raw level */
	int count;    /* consecutive samples agreeing on raw */
};

static void chumby_input_sample(struct chumby_input *k, int level)
{
	if (level == k->raw) {
		if (k->count < DEBOUNCE_SAMPLES)
			k->count++;
	} else {
		k->raw = level;
		k->count = 1;
	}
	if (k->count >= DEBOUNCE_SAMPLES && k->stable != k->raw)
		k->stable = k->raw;
}

/*
 * Gray-code quadrature decode. Accepted transitions follow the gray
 * cycle 00 -> 01 -> 11 -> 10 (CW) or its reverse (CCW); anything else
 * (multi-bit jump = still bouncing) is ignored.
 */
static int chumby_gray_step(int prev, int cur)
{
	switch ((prev << 2) | cur) {
	case (0 << 2) | 1:
	case (1 << 2) | 3:
	case (3 << 2) | 2:
	case (2 << 2) | 0:
		return 1;   /* CW */
	case (1 << 2) | 0:
	case (3 << 2) | 1:
	case (2 << 2) | 3:
	case (0 << 2) | 2:
		return -1;  /* CCW */
	default:
		return 0;
	}
}

static int do_chumby_keys(struct cmd_tbl *cmdtp, int flag, int argc,
			  char *const argv[])
{
	static const struct {
		unsigned int gpio;
		const char *name;
	} buttons[] = {
		{ GPIO_BTN_DOWN,  "DOWN"  },
		{ GPIO_BTN_UP,    "UP"    },
		{ GPIO_BTN_RIGHT, "RIGHT" },
		{ GPIO_BTN_LEFT,  "LEFT"  },
		{ GPIO_BTN_BEND,  "BEND"  },
	};
	struct chumby_input knob[2], btn[ARRAY_SIZE(buttons)];
	int knob_state = 0;
	int knob_prev = 0;
	int detents = 0;
	unsigned long timeout_s = 60;
	unsigned long iters, i;
	int ret = 0;

	if (argc > 1)
		timeout_s = simple_strtoul(argv[1], NULL, 0);
	/* one loop iteration is one DEBOUNCE_MS sample */
	iters = timeout_s * 1000 / DEBOUNCE_MS;

	mxs_iomux_setup_multiple_pads(input_pads, ARRAY_SIZE(input_pads));
	for (i = 0; i < 2; i++)
		gpio_direction_input(i ? GPIO_KNOB_B : GPIO_KNOB_A);
	for (i = 0; i < ARRAY_SIZE(buttons); i++)
		gpio_direction_input(buttons[i].gpio);

	printf("chumby_keys: polling knob + buttons for %lus\n"
	       "           (BEND exits early)\n", timeout_s);
	printf("  knob A=%d B=%d", gpio_get_value(GPIO_KNOB_A),
	       gpio_get_value(GPIO_KNOB_B));
	for (i = 0; i < ARRAY_SIZE(buttons); i++)
		printf("  %s=%d", buttons[i].name,
		       gpio_get_value(buttons[i].gpio));
	printf("\n");

	for (i = 0; i < iters; i++) {
		/* knob */
		chumby_input_sample(&knob[0], gpio_get_value(GPIO_KNOB_A));
		chumby_input_sample(&knob[1], gpio_get_value(GPIO_KNOB_B));
		knob_state = (knob[0].stable << 1) | knob[1].stable;
		if (knob_state != knob_prev) {
			int dir = chumby_gray_step(knob_prev, knob_state);

			if (dir > 0) {
				detents++;
				printf("knob: CW  (%d detents)\n", detents);
			} else if (dir < 0) {
				detents--;
				printf("knob: CCW (%d detents)\n", detents);
			}
			knob_prev = knob_state;
		}

		/* buttons: active low, report press and release edges */
		for (i = 0; i < ARRAY_SIZE(buttons); i++) {
			int prev_stable = btn[i].stable;

			chumby_input_sample(&btn[i],
					      gpio_get_value(buttons[i].gpio));
			if (btn[i].stable == prev_stable)
				continue;
			if (btn[i].stable == 0)
				printf("btn: %s pressed\n", buttons[i].name);
			else
				printf("btn: %s released\n", buttons[i].name);
		}

		if (btn[4].stable == 0)   /* BEND */
			break;

		mdelay(DEBOUNCE_MS);
	}

	printf("chumby_keys: done (%d net detents)\n", detents);
	return ret;
}
U_BOOT_CMD(chumby_keys, 2, 0, do_chumby_keys,
	"poll the knob and front buttons, print events to the console\n"
	"    chumby_keys [timeout_s]\n"
	"    prints knob detents (CW/CCW) and button press/release events;\n"
	"    exits on BEND press or after timeout_s seconds (default 60).\n",
	"chumby_keys 30\n");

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
