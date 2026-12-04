#ifndef PEDAL_GPIO_INPUT_H
#define PEDAL_GPIO_INPUT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Claim only free, named BCM header inputs, with internal pull-ups. */
int gpio_input_request(const char *path, const unsigned *offsets, size_t count, bool edges);
bool gpio_input_read(int fd, size_t count, unsigned *bits);
uint64_t gpio_input_now_ns(void);

#endif
