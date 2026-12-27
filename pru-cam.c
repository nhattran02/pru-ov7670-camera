/*
 * OV7670 QVGA (320x240) frame capture for PRU0
 *
 * Wiring (pinmux is set in the Linux device tree):
 *   D0    -> P9_31   R31 bit 0
 *   D1    -> P9_29   R31 bit 1
 *   D2    -> P9_30   R31 bit 2
 *   D3    -> P9_28   R31 bit 3
 *   D4    -> P9_42   R31 bit 4
 *   D5    -> P9_27   R31 bit 5
 *   D6    -> P9_41   R31 bit 6
 *   D7    -> P9_25   R31 bit 7
 *   PCLK  -> P8_16   R31 bit 14
 *   VSYNC -> P8_15   R31 bit 15
 *   HREF  -> P9_24   R31 bit 16
 *   XCLK  <- P9_14   10 MHz PWM from Linux
 *
 * Memory:
 *                  PRU address   Linux address
 *   Control        0x00010000    0x4A310000   (PRU shared RAM)
 *   Frame data     0x9F000000    0x9F000000   (reserved DDR)
 *
 * Control words:
 *   [0]  write 1 to request a frame, PRU writes 0 when done
 *   [1]  lines captured
 *   [2]  bytes in the last line
 */
#include <stdint.h>

/* R31 input bits */
#define DATA_MASK       0xFFu           /* D0-D7 */
#define PCLK_BIT        (1u << 14)
#define VSYNC_BIT       (1u << 15)
#define HREF_BIT        (1u << 16)

/* Frame size */
#define WIDTH_BYTES     640             /* 320 pixels x 2 bytes */
#define HEIGHT          240

/* PRU configuration: clear STANDBY_INIT to reach DDR */
#define PRU_SYSCFG      (*(volatile uint32_t *)0x00026004)
#define STANDBY_INIT    (1u << 4)

#define CONTROL         ((volatile uint32_t *)0x00010000)
#define FRAME           ((volatile uint32_t *)0x9F000000)

static inline uint32_t read_r31(void)
{
	uint32_t value;

	asm volatile("mov %0, r31" : "=r" (value));

	return value;
}

static inline void wait_high(uint32_t pin)
{
	while (!(read_r31() & pin)) {
	}
}

static inline void wait_low(uint32_t pin)
{
	while (read_r31() & pin) {
	}
}

/*
 * QVGA timing (YUV422):
 *
 *   VSYNC _|‾|______________________________________|‾|_
 *
 *   HREF  _____|‾‾‾‾‾|___|‾‾‾‾‾|___ ... ___|‾‾‾‾‾|_____
 *               line 0    line 1            line 239
 *
 *   HREF  __|‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾|__
 *
 *   PCLK  ____|‾‾‾|___|‾‾‾|___|‾‾‾|___|‾‾‾|_______
 *
 *   D0-D7 --< B0  ><  B1  ><  B2  ><  B3  >-------
 */

/* Capture one line into DDR, return the number of bytes received */
static uint32_t capture_one_line(uint32_t line_num)
{
	uint32_t byte_count = 0;
	uint32_t word = 0;

	while (1) {
		uint32_t pins, data, index;

		wait_low(PCLK_BIT);
		wait_high(PCLK_BIT);
		pins = read_r31();

		/* HREF low: end of line */
		if (!(pins & HREF_BIT))
			break;

		/* pack 4 bytes into one 32-bit word */
		data = pins & DATA_MASK;
		word |= data << ((byte_count % 4) * 8);

		if (byte_count % 4 == 3) {
			if (line_num < HEIGHT && byte_count < WIDTH_BYTES) {
				index = line_num * (WIDTH_BYTES / 4) + byte_count / 4;
				FRAME[index] = word;
			}
			word = 0;
		}

		byte_count++;
	}

	return byte_count;
}

int main(void)
{
	uint32_t lines, bytes;

	PRU_SYSCFG &= ~STANDBY_INIT;
	CONTROL[0] = 0;

	while (1) {
		/* wait until Linux requests a frame */
		while (CONTROL[0] == 0) {
		}

		/* a new frame starts when the VSYNC pulse ends */
		wait_high(VSYNC_BIT);
		wait_low(VSYNC_BIT);

		lines = 0;
		bytes = 0;

		/* capture lines until the next VSYNC pulse */
		while (!(read_r31() & VSYNC_BIT)) {
			if (read_r31() & HREF_BIT) {
				bytes = capture_one_line(lines);
				lines++;
			}
		}

		CONTROL[1] = lines;
		CONTROL[2] = bytes;
		CONTROL[0] = 0;		/* done */
	}
}