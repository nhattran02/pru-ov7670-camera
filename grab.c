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
	FILE *out;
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

	ctrl[0] = 1;	/* request one frame */
	for (i = 0; i < 500 && ctrl[0]; i++)
		usleep(10000);

	if (ctrl[0]) {
		printf("timeout: no frame\n");
		return 1;
	}
	printf("lines=%u bytes/line=%u\n", (unsigned)ctrl[1], (unsigned)ctrl[2]);

	for (i = 0; i < FRAME_SIZE / 4; i++)
		buf[i] = frame[i];

	out = fopen("/frame.raw", "wb");
	if (!out) {
		perror("/frame.raw");
		return 1;
	}
	fwrite(buf, 1, FRAME_SIZE, out);
	fclose(out);

	return 0;
}
