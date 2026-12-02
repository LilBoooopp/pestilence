#include "../include/famine.h"

static inline uint64_t rdtsc(void) {
	uint32_t a, d;
	asm volatile("rdtsc" : "=a"(a), "=d"(d));
	return ((uint64_t)d << 32) | a;
}

#define TIMING_SAMPLES	16
#define TIMING_THRESHOLD	5000

bool timing_watched(void)
{
	uint64_t best = (uint64_t)-1;
	for (int i = 0; i < TIMING_SAMPLES; i++) {
		uint64_t t0 = rdtsc();
		uint64_t t1 = rdtsc();
		uint64_t d = t1 - t0;
		if (d < best)
			best = d;
	}
	return best > TIMING_THRESHOLD;
}

#if NOSTD

bool is_traced(void) {
	int fd = open("/proc/self/status", O_RDONLY, 0);
	if (fd < 0)
		return (false);
	char buf[512];
	ssize_t n = read(fd, buf, sizeof(buf) - 1);
	close(fd);
	if (n <= 0)
		return (false);
	buf[n] = '\0';
	char *p = memmem(buf, n, "TracerPid:\t", 11);
	if (!p)
		return (false);
	p += 11;
	return (*p != '0' || (p[1] >= '0' && p[1] <= '9'));
}

#else

bool is_traced(void) {
	FILE *f = fopen("/proc/self/status", "r");
	if (!f) return (false);
	char line[256];
	while (fgets(line, sizeof(line), f)) {
		if (strncmp(line, "TracerPid:\t", 11) == 0) {
			fclose(f);
			return (line[11] != '0' || (line[12] >= '0' && line [12] <= '9'));
		}
	}
	fclose(f);
	return (false);
}

#endif
