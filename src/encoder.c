#define _POSIX_C_SOURCE 200809L
#include "encoder_input.h"
#include "gpio_input.h"
#include "socket_client.h"

#include <errno.h>
#include <linux/gpio.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* BCM GPIO numbers. These are exclusively inputs, never the ADAC I2C/I2S pins. */
static const unsigned pin_map[4][3] = {{10, 9, 22}, {6, 13, 5}, {23, 24, 26}, {8, 7, 25}};
static const unsigned *offsets = pin_map[0];
static unsigned encoder_number = 1;
static volatile sig_atomic_t running = 1;
static void stop(int unused) { (void)unused; running = 0; }

static bool send_action(const char *command)
{
    char indexed[128];
    snprintf(indexed, sizeof(indexed), "encoder %u %s", encoder_number, command + 8);
    char *reply = pedal_send(indexed);
    bool ok = reply && strncmp(reply, "error:", 6) != 0;
    if(!ok) fprintf(stderr, "Encoder %u: %s: %s", encoder_number, indexed, reply ? reply : "engine unavailable\n");
    free(reply);
    return ok;
}

static unsigned ab_state(unsigned bits) { return ((bits & 1) << 1) | ((bits >> 1) & 1); }

static bool deliver(int *steps, bool press, bool reverse)
{
    bool ok = true;
    if(*steps) {
        char command[48];
        int amount = reverse ? -*steps : *steps;
        if(amount > 1000) amount = 1000;
        if(amount < -1000) amount = -1000;
        snprintf(command, sizeof(command), "encoder turn %d", amount);
        ok = send_action(command);
        if(ok) fprintf(stderr, "Encoder %u: turn %+d\n", encoder_number, amount);
        *steps = 0;
    }
    if(press) {
        bool applied = send_action("encoder press");
        if(applied) fprintf(stderr, "Encoder %u: button pressed\n", encoder_number);
        ok = applied && ok;
    }
    return ok;
}

/* Deterministic integration tests without claiming any GPIO: ms A B button_level. */
static int replay(const char *path, unsigned edges_per_step, bool reverse)
{
    FILE *file = fopen(path, "r");
    if(!file) { perror(path); return 1; }
    EncoderInput decoder;
    unsigned a, b, button;
    unsigned long long ms, previous = 0;
    bool initialized = false;
    int pending = 0, result = 0;
    char line[128], extra;
    while(fgets(line, sizeof(line), file)) {
        if(line[0] == '#' || line[0] == '\n') continue;
        if(sscanf(line, "%llu %u %u %u %c", &ms, &a, &b, &button, &extra) != 4 ||
           a > 1 || b > 1 || button > 1 || ms < previous || ms > UINT64_MAX / 1000000) {
            fprintf(stderr, "Invalid replay sample\n"); result = 2; break;
        }
        previous = ms;
        if(!initialized) { encoder_input_init(&decoder, (a << 1) | b, !button, edges_per_step, ms * 1000000); initialized = true; }
        else {
            EncoderAction action = encoder_input_sample(&decoder, (a << 1) | b, !button, ms * 1000000);
            pending += action.steps;
            if(!deliver(&pending, action.press, reverse)) { result = 1; break; }
        }
    }
    fclose(file);
    return initialized ? result : 2;
}

int main(int argc, char **argv)
{
    const char *chip = "/dev/gpiochip0", *replay_path = NULL;
    bool reverse = false;
    unsigned edges_per_step = 4;
    for(int i = 1; i < argc; ++i) {
        if(strcmp(argv[i], "--index") == 0 && i + 1 < argc && strlen(argv[i+1]) == 1 &&
           argv[i+1][0] >= '1' && argv[i+1][0] <= '4') {
            encoder_number = (unsigned)(argv[++i][0] - '0');
            offsets = pin_map[encoder_number - 1];
        } else if(strcmp(argv[i], "--chip") == 0 && i + 1 < argc) chip = argv[++i];
        else if(strcmp(argv[i], "--reverse") == 0) reverse = true;
        else if(strcmp(argv[i], "--edges-per-step") == 0 && i + 1 < argc &&
                (strcmp(argv[i+1], "2") == 0 || strcmp(argv[i+1], "4") == 0)) edges_per_step = (unsigned)atoi(argv[++i]);
        else if(strcmp(argv[i], "--replay") == 0 && i + 1 < argc) replay_path = argv[++i];
        else { fprintf(stderr, "Usage: pedal-encoder [--index 1-4] [--chip /dev/gpiochip0] [--reverse] [--edges-per-step 2|4] [--replay FILE]\n"); return 2; }
    }
    if(replay_path) return replay(replay_path, edges_per_step, reverse);
    signal(SIGINT, stop); signal(SIGTERM, stop);
    int fd = gpio_input_request(chip, offsets, 3, true);
    if(fd < 0) { perror("Encoder GPIO inputs unavailable"); return 1; }
    unsigned bits;
    if(!gpio_input_read(fd, 3, &bits)) { perror("Encoder initial read"); close(fd); return 1; }
    uint64_t sampled_at = gpio_input_now_ns(), last_send = sampled_at, last_heartbeat = 0;
    EncoderInput decoder;
    encoder_input_init(&decoder, ab_state(bits), !(bits & 4), edges_per_step, sampled_at);
    fprintf(stderr, "Encoder %u: GPIO%u=A GPIO%u=B GPIO%u=button, input pull-ups, %u edges/step%s\n",
            encoder_number, offsets[0], offsets[1], offsets[2], edges_per_step, reverse ? ", reversed" : "");
    int pending = 0, result = 0;
    uint32_t sequence = 0;
    while(running) {
        struct pollfd item = {.fd = fd, .events = POLLIN};
        int ready = poll(&item, 1, 10);
        if(ready < 0 && errno == EINTR) continue;
        if(ready < 0 || (item.revents & (POLLERR | POLLHUP | POLLNVAL))) { result = 1; break; }
        unsigned presses = 0;
        if(ready > 0) {
            struct gpio_v2_line_event events[64];
            ssize_t bytes;
            while((bytes = read(fd, events, sizeof(events))) > 0) {
                if(bytes % sizeof(events[0])) { result = 1; break; }
                for(size_t i = 0; i < (size_t)bytes / sizeof(events[0]); ++i) {
                    struct gpio_v2_line_event *event = &events[i];
                    bool gap = sequence && event->seqno != sequence + 1;
                    sequence = event->seqno;
                    if(gap) {
                        fprintf(stderr, "Encoder %u event overflow; resynchronizing inputs\n", encoder_number);
                        if(!gpio_input_read(fd, 3, &bits)) { result = 1; break; }
                        sampled_at = gpio_input_now_ns(); pending = 0; presses = 0;
                        encoder_input_init(&decoder, ab_state(bits), !(bits & 4), edges_per_step, sampled_at);
                    }
                    if(event->timestamp_ns <= sampled_at) continue;
                    int index = event->offset == offsets[0] ? 0 : event->offset == offsets[1] ? 1 : event->offset == offsets[2] ? 2 : -1;
                    if(index < 0) continue;
                    if(event->id == GPIO_V2_LINE_EVENT_RISING_EDGE) bits |= 1U << index;
                    else bits &= ~(1U << index);
                    EncoderAction action = encoder_input_sample(&decoder, ab_state(bits), !(bits & 4), event->timestamp_ns);
                    pending += action.steps;
                    if(action.press) presses++;
                }
                if(result) break;
            }
            if(bytes == 0 || (bytes < 0 && errno != EAGAIN && errno != EINTR)) { result = 1; break; }
        }
        if(result) break;
        uint64_t time = gpio_input_now_ns();
        EncoderAction action = encoder_input_sample(&decoder, ab_state(bits), !(bits & 4), time);
        if(pending && time - last_send >= 40000000) { deliver(&pending, false, reverse); last_send = time; }
        if(action.press) presses++;
        while(presses > 0) { deliver(&pending, true, reverse); presses--; }
        if(time - last_heartbeat >= 1000000000) { send_action("encoder heartbeat"); last_heartbeat = time; }
    }
    close(fd);
    send_action("encoder disconnect");
    return result;
}
