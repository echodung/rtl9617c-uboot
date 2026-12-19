/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * raw_trace.h - bare-metal serial trace with zero dependencies.
 *
 * Writes directly to the Cortina UART TX FIFO, with no dependency on
 * DM, global_data, console or printf.  Safe in both the F phase (before
 * relocation) and the R phase (before console_init_r registers "In:").
 *
 * The register layout mirrors drivers/serial/serial_cortina.c:
 *   UTX_DATA  (base + 0x10)  32-bit write, one character
 *   UINFO     (base + 0x18)  bit2 = TX FIFO full
 *
 * The FIFO-full wait is bounded so a wedged UART can never turn this
 * helper into a new hang point.
 */
#ifndef __RAW_TRACE_H
#define __RAW_TRACE_H

#include <asm/io.h>

#define RT_UART_BASE	0xf43291b0UL
#define RT_UTX_DATA	(RT_UART_BASE + 0x10)
#define RT_UINFO	(RT_UART_BASE + 0x18)
#define RT_TX_FULL	(1u << 2)

static inline void raw_trace(const char *s)
{
	unsigned int spin;

	if (!s)
		return;
	while (*s) {
		for (spin = 0; spin < 200000; spin++)
			if (!(readl(RT_UINFO) & RT_TX_FULL))
				break;
		writel((unsigned int)(unsigned char)*s++, RT_UTX_DATA);
	}
}

static inline void raw_trace_hex(const char *s, unsigned long v)
{
	static const char hexd[16] = "0123456789abcdef";
	char buf[19];
	int i;

	buf[0] = '0';
	buf[1] = 'x';
	for (i = 0; i < 16; i++)
		buf[2 + i] = hexd[(v >> ((15 - i) * 4)) & 0xf];
	buf[18] = '\0';

	raw_trace(s);
	raw_trace(buf);
	raw_trace("\n");
}

#endif /* __RAW_TRACE_H */
