/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Copyright (C) 2013 Marek Vasut <marex@denx.de>
 */
#ifndef __CONFIGS_MX23_CHUMBY_H__
#define __CONFIGS_MX23_CHUMBY_H__

/* System configurations */
//masquerade as olimex mx233
//#define CONFIG_MACH_TYPE	4105
//Sigmatel STMP378x from http://arm.linux.org.uk/devloper/machines
#define CONFIG_MACH_TYPE	1733

#define CONFIG_CMDLINE_TAG
//#define CONFIG_SERIAL_TAG

/* U-Boot Commands */

/* Memory configuration */
#define PHYS_SDRAM_1			0x40000000	/* Base address */
//basic chumby
//#define PHYS_SDRAM_1_SIZE		0x08000000	/* Max 128 MB RAM */
#define PHYS_SDRAM_1_SIZE		0x04000000	/* 64 MB RAM */
#define CONFIG_SYS_SDRAM_BASE		PHYS_SDRAM_1

/* USB */
#ifdef CONFIG_CMD_USB
#define CONFIG_EHCI_MXS_PORT0
#define CONFIG_USB_MAX_CONTROLLER_COUNT 1
#endif

/* Framebuffer support */
#ifdef CONFIG_VIDEO
#define CONFIG_VIDEO_LOGO
#define CONFIG_SPLASH_SCREEN
#define CONFIG_BMP_16BPP
#define CONFIG_VIDEO_BMP_RLE8
#define CONFIG_VIDEO_BMP_GZIP
#define CONFIG_SYS_VIDEO_LOGO_MAX_SIZE  (512 << 10)
#endif

/* Booting Linux */
#define CONFIG_CMD_BOOTZ 
#define CONFIG_BOOTFILE		"zImage"
#define CONFIG_LOADADDR		0x42000000
#define CONFIG_SYS_LOAD_ADDR	CONFIG_LOADADDR

/* Extra Environment */
#define CONFIG_EXTRA_ENV_SETTINGS \
	"script=boot.scr\0"	\
	"zimage=/boot/zImage\0" \
	"console=ttyAMA0\0" \
	/* Console routing: output to serial and the panel ("vga" is the cfb
	 * console device); input stays on serial so loadb/kermit recovery
	 * keeps working. If video init fails, iomux_doenv silently drops the
	 * missing device and serial keeps working. */ \
	"stdin=serial\0" \
	"stdout=serial,vga\0" \
	"stderr=serial\0" \
	/* NanoVision NMA35QV65: 320x240 RGB666 at 6 MHz pixel clock. Timings
	 * from the kernel's panel-simple nanovision_nma35qv65_mode; sync:3 =
	 * HSYNC+VSYNC active-high. DE is left active-low (mxsfb default). */ \
	"videomode=video=ctfb:x:320,y:240,depth:18,pclk_khz:6000," \
		"le:38,ri:20,up:15,lo:4,hs:30,vs:3,sync:3,vmode:0\0" \
	"fdt_file=/boot/imx23-chumby.dtb\0" \
	"fdt_addr=0x41000000\0" \
	"boot_fdt=try\0" \
	"mmcdev=0\0" \
	"mmcpart=3\0" \
	"mmcroot=/dev/mmcblk0p3 rw rootwait\0" \
	"mmcargs=setenv bootargs console=${console},${baudrate} " \
		"rootfstype=ext4 ssp1=mmc ram=64M net.ifnames=0 " \
		"root=${mmcroot} ${ab_bootargs} debug\0" \
	"loadbootscript="  \
		"ext4load mmc ${mmcdev}:${mmcpart} ${loadaddr} ${script};\0" \
	"bootscript=echo Running bootscript from mmc ...; "	\
		"source\0" \
	"loadzimage=ext4load mmc ${mmcdev}:${mmcpart} ${loadaddr} ${zimage}\0" \
	"loadfdt=ext4load mmc ${mmcdev}:${mmcpart} ${fdt_addr} ${fdt_file}\0" \
	"ab_slot_select=" \
		"if test -z \"${ab_boot_target}\"; then " \
			"setenv ab_boot_target A; " \
		"fi; " \
		"if test -z \"${ab_unconfirmed}\"; then " \
			"setenv ab_unconfirmed 0; " \
		"fi; " \
		"if test -z \"${ab_boot_attempts}\"; then " \
			"setenv ab_boot_attempts 0; " \
		"fi; " \
		"if test \"${ab_unconfirmed}\" -eq 1; then " \
			"setexpr ab_boot_attempts \"${ab_boot_attempts}\" + 1; " \
			"if test \"${ab_boot_attempts}\" -ge 3; then " \
				"echo A/B: boot attempts exceeded, falling back; " \
				"if test \"${ab_boot_target}\" = A; then " \
					"setenv ab_boot_target B; " \
				"else " \
					"setenv ab_boot_target A; " \
				"fi; " \
				"setenv ab_unconfirmed 0; " \
				"setenv ab_boot_attempts 0; " \
				"saveenv; " \
			"else " \
				"saveenv; " \
			"fi; " \
		"fi; " \
		"if test \"${ab_boot_target}\" = A; then " \
			"setenv mmcpart 3; " \
			"setenv mmcroot /dev/mmcblk0p3 rw rootwait; " \
			"setenv ab_slot A; " \
		"else " \
			"setenv mmcpart 6; " \
			"setenv mmcroot /dev/mmcblk0p6 rw rootwait; " \
			"setenv ab_slot B; " \
		"fi; " \
		"setenv ab_bootargs slot=\"${ab_slot}\";\0" \
	"mmcboot=echo Booting from mmc ...; " \
		"run mmcargs; " \
		"if test ${boot_fdt} = yes || test ${boot_fdt} = try; then " \
			"if run loadfdt; then " \
				"bootz ${loadaddr} - ${fdt_addr}; " \
			"else " \
				"if test ${boot_fdt} = try; then " \
					"bootm; " \
				"else " \
					"echo WARN: Cannot load the DT; " \
				"fi; " \
			"fi; " \
		"else " \
			"bootm; " \
		"fi;\0" \
	

#define CONFIG_BOOTCOMMAND \
	"mmc dev ${mmcdev}; if mmc rescan; then " \
		"run ab_slot_select; " \
		"if run loadzimage; then " \
		"mw.l 0x80030008 0x00000001; " \
		"run mmcboot; " \
		"fi; " \
	"fi"
/* The mw.l above clears LCDIF CTRL.RUN (bit 0 via REG_CLR at base+8)
 * so the kernel's atomic_enable starts LCDIF from a stopped state.
 * Without this, the panel's horizontal sync does not resync when the
 * kernel takes over from u-boot, causing a persistent rightward shift.
 */

/* The rest of the configuration is shared */
#include <configs/mxs.h>

#endif /* __CONFIGS_MX23_CHUMBY_H__ */
