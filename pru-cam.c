/*
 * OV7670 frame counter for PRU0
 *
 * Wiring (pinmux is set in the Linux device tree):
 *   VSYNC -> P8_15   R31 bit 15
 *   HREF  -> P9_31   R31 bit 0
 *   PCLK  -> P9_29   R31 bit 1
 *   XCLK  <- P9_14   10 MHz PWM from Linux
 */
#include <stdint.h>

#define VSYNC   (1u << 15)
#define HREF    (1u << 0)
#define PCLK    (1u << 1)

/* PRU shared RAM, seen by Linux at 0x4A310000 */
#define SHARED_RAM  ((volatile uint32_t *)0x00010000)
#define FW_MARKER   0xCAFE0003

/* Read all input pins. Inline asm avoids a pru-gcc crash. */
static uint32_t read_r31(void)
{
	uint32_t value;

	asm volatile("mov %0, r31" : "=r" (value));

	return value;
}

static int is_high(uint32_t pin)
{
	if (read_r31() & pin)
		return 1;

	return 0;
}

static void wait_high(uint32_t pin)
{
	while (!is_high(pin)) {
		/* do nothing */
	}
}

static void wait_low(uint32_t pin)
{
	while (is_high(pin)) {
		/* do nothing */
	}
}

/* Count the bytes of one line: one byte per PCLK rising edge */
static uint32_t count_line(void)
{
	uint32_t clocks = 0;

	while (1) {
		/* wait for the next rising edge */
		wait_low(PCLK);
		wait_high(PCLK);

		/* HREF low means the line has ended */
		if (!is_high(HREF))
			break;

		clocks++;
	}

	return clocks;
}

/*
 * Timing (default VGA, YUV422):
 *
 *   VSYNC _|‾|______________________________________|‾|_
 *   HREF  _____|‾‾‾‾‾|___|‾‾‾‾‾|___ ... ___|‾‾‾‾‾|_____
 *               line 0    line 1            line 479
 *
 *   HREF  __|‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾|__
 *   PCLK  ____|‾‾‾|___|‾‾‾|___|‾‾‾|___|‾‾‾|_______
 *   D0-D7 --< B0  ><  B1  ><  B2  ><  B3  >-------
 */
int main(void)
{
	uint32_t frames = 0;
	uint32_t lines;
	uint32_t clocks_per_line;

	SHARED_RAM[0] = 0;		/* frames */
	SHARED_RAM[1] = 0;		/* lines per frame */
	SHARED_RAM[2] = 0;		/* PCLK edges per line */
	SHARED_RAM[3] = FW_MARKER;

	while (1) {
		lines = 0;
		clocks_per_line = 0;

		/* A new frame starts when the VSYNC pulse ends */
		wait_high(VSYNC);
		wait_low(VSYNC);

		/* Count lines until the next VSYNC pulse */
		while (!is_high(VSYNC)) {
			if (is_high(HREF)) {
				clocks_per_line = count_line();
				lines++;
			}
		}

		frames++;

		SHARED_RAM[0] = frames;
		SHARED_RAM[1] = lines;
		SHARED_RAM[2] = clocks_per_line;
	}
}
