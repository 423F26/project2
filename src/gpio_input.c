#define _POSIX_C_SOURCE 200809L
#include "gpio_input.h"
#include <errno.h>
#include <fcntl.h>
#include <linux/gpio.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

uint64_t gpio_input_now_ns(void)
{
    struct timespec time;
    clock_gettime(CLOCK_MONOTONIC, &time);
    return (uint64_t)time.tv_sec * 1000000000 + (uint64_t)time.tv_nsec;
}

int gpio_input_request(const char *path, const unsigned *offsets, size_t count, bool edges)
{
    if(!count || count > 3) { errno = EINVAL; return -1; }
    int chip = open(path, O_RDONLY | O_CLOEXEC);
    if(chip < 0) return -1;
    for(size_t i = 0; i < count; ++i) {
        struct gpio_v2_line_info info = {.offset = offsets[i]};
        char expected[16];
        snprintf(expected, sizeof(expected), "GPIO%u", offsets[i]);
        if(ioctl(chip, GPIO_V2_GET_LINEINFO_IOCTL, &info) < 0 ||
           strcmp(info.name, expected) || (info.flags & GPIO_V2_LINE_FLAG_USED)) {
            fprintf(stderr, "%s must be a free header input on %s (check SPI/other GPIO users)\n", expected, path);
            close(chip);
            errno = EBUSY;
            return -1;
        }
    }
    struct gpio_v2_line_request request = {.num_lines = (unsigned)count, .event_buffer_size = 256};
    memcpy(request.offsets, offsets, count * sizeof(*offsets));
    snprintf(request.consumer, sizeof(request.consumer), "riffline-controls");
    request.config.flags = GPIO_V2_LINE_FLAG_INPUT | GPIO_V2_LINE_FLAG_BIAS_PULL_UP;
    if(edges) request.config.flags |= GPIO_V2_LINE_FLAG_EDGE_RISING | GPIO_V2_LINE_FLAG_EDGE_FALLING;
    int result = ioctl(chip, GPIO_V2_GET_LINE_IOCTL, &request);
    int saved_errno = errno;
    close(chip);
    errno = saved_errno;
    if(result == 0 && fcntl(request.fd, F_SETFL, O_NONBLOCK) < 0) {
        close(request.fd);
        return -1;
    }
    return result < 0 ? -1 : request.fd;
}

bool gpio_input_read(int fd, size_t count, unsigned *bits)
{
    struct gpio_v2_line_values values = {.mask = (1ULL << count) - 1};
    if(ioctl(fd, GPIO_V2_LINE_GET_VALUES_IOCTL, &values) < 0) return false;
    *bits = (unsigned)(values.bits & values.mask);
    return true;
}
