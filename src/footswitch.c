#define _POSIX_C_SOURCE 200809L
#include "encoder_input.h"
#include "gpio_input.h"
#include "socket_client.h"
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static volatile sig_atomic_t running = 1;
static void stop(int unused) { (void)unused; running = 0; }

static bool set_position(unsigned number, bool closed)
{
    char command[32];
    snprintf(command, sizeof(command), "switch %u set %s", number, closed ? "on" : "off");
    char *reply = pedal_send(command);
    bool ok = reply && strncmp(reply, "error:", 6) != 0;
    if(!ok) fprintf(stderr, "Switch %u: %s", number, reply ? reply : "engine unavailable\n");
    free(reply);
    return ok;
}

/* Replay records: milliseconds level (1=open, 0=grounded). */
static int replay(const char *path, unsigned number)
{
    FILE *file = fopen(path, "r");
    if(!file) { perror(path); return 1; }
    SwitchInput input;
    bool initialized = false;
    unsigned level;
    unsigned long long ms, previous = 0;
    int result = 0;
    char line[128], extra;
    while(fgets(line, sizeof(line), file)) {
        if(line[0] == '#' || line[0] == '\n') continue;
        if(sscanf(line, "%llu %u %c", &ms, &level, &extra) != 2 || level > 1 ||
           ms < previous || ms > UINT64_MAX / 1000000) { result = 2; break; }
        previous = ms;
        if(!initialized) {
            switch_input_init(&input, !level, ms * 1000000);
            initialized = true;
        } else if(switch_input_sample(&input, !level, ms * 1000000) && !set_position(number, input.closed)) {
            result = 1; break;
        }
    }
    if(ferror(file)) result = 1;
    fclose(file);
    return initialized ? result : 2;
}

int main(int argc, char **argv)
{
    const unsigned pins[] = {4, 17, 27};
    const char *chip = "/dev/gpiochip0", *replay_path = NULL;
    unsigned number = 1;
    for(int i = 1; i < argc; ++i) {
        if(!strcmp(argv[i], "--chip") && i + 1 < argc) chip = argv[++i];
        else if(!strcmp(argv[i], "--index") && i + 1 < argc && strlen(argv[i+1]) == 1 &&
                argv[i+1][0] >= '1' && argv[i+1][0] <= '3') number = (unsigned)(argv[++i][0] - '0');
        else if(!strcmp(argv[i], "--replay") && i + 1 < argc) replay_path = argv[++i];
        else { fprintf(stderr, "Usage: pedal-footswitch [--index 1-3] [--chip /dev/gpiochip0] [--replay FILE]\n"); return 2; }
    }
    if(replay_path) return replay(replay_path, number);
    signal(SIGINT, stop); signal(SIGTERM, stop);
    unsigned pin = pins[number - 1], bits;
    int fd = gpio_input_request(chip, &pin, 1, false);
    if(fd < 0) { perror("Switch GPIO input unavailable"); return 1; }
    if(!gpio_input_read(fd, 1, &bits)) { perror("Switch initial read"); close(fd); return 1; }
    SwitchInput input;
    switch_input_init(&input, !bits, gpio_input_now_ns());
    fprintf(stderr, "Latching switch %u: GPIO%u, grounded=bypassed, open=active, input pull-up\n", number, pin);
    int result = 0;
    bool pending = false;
    uint64_t last_attempt = 0;
    while(running) {
        if(!gpio_input_read(fd, 1, &bits)) { perror("Switch read"); result = 1; break; }
        uint64_t now = gpio_input_now_ns();
        bool changed = switch_input_sample(&input, !bits, now);
        pending = pending || changed;
        if(pending && (changed || now - last_attempt >= 100000000)) {
            pending = !set_position(number, input.closed);
            last_attempt = now;
        }
        struct timespec interval = {.tv_nsec = 5000000};
        while(nanosleep(&interval, &interval) < 0 && errno == EINTR && running) {}
    }
    close(fd);
    return result;
}
