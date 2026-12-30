/* Stream OV7670 frames (320x240 UYVY) from the PRU to stdout */
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

#define FRAME_SIZE  (320 * 240 * 2)

static uint32_t buf[FRAME_SIZE / 4];

int main(void)
{
	int fd = open("/dev/mem", O_RDWR | O_SYNC);
	volatile uint32_t *ctrl, *frame;
	int i;

	if (fd < 0) {
		perror("/dev/mem");
		return 1;
	}

	ctrl = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_SHARED,
		    fd, 0x4A310000);
	frame = mmap(NULL, FRAME_SIZE, PROT_READ, MAP_SHARED,
		     fd, 0x9F000000);
	if (ctrl == MAP_FAILED || frame == MAP_FAILED) {
		perror("mmap");
		return 1;
	}

	for (;;) {
		ctrl[0] = 1;	/* request one frame */
		for (i = 0; i < 2500 && ctrl[0]; i++)
			usleep(2000);
		if (ctrl[0]) {
			fprintf(stderr, "timeout: no frame\n");
			return 1;
		}

		for (i = 0; i < FRAME_SIZE / 4; i++)
			buf[i] = frame[i];

		if (fwrite(buf, 1, FRAME_SIZE, stdout) != FRAME_SIZE ||
		    fflush(stdout))
			return 0;	/* viewer closed */
	}
}