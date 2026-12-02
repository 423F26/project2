#include "pedal.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition) do { if(!(condition)) { \
    fprintf(stderr, "check failed: %s at line %d\n", #condition, __LINE__); abort(); \
} } while(0)

static int16_t feed(Engine *engine, int value, size_t frames)
{
    int16_t input[128], output[128];
    for(size_t i = 0; i < 128; ++i) input[i] = (int16_t)value;
    int16_t last = 0;
    while(frames) {
        size_t count = frames > 128 ? 128 : frames;
        engine_process(engine, input, output, count);
        for(size_t i = 0; i < count; ++i) CHECK(abs(output[i]) <= abs(value));
        last = output[count - 1];
        frames -= count;
    }
    return last;
}

static Engine *new_gate(int rate, double attack, double hold, double release)
{
    Engine *engine = malloc(sizeof(*engine));
    CHECK(engine && engine_init(engine, rate, 128, 1));
    Pedal *gate = engine_find(engine, "noise-gate");
    CHECK(gate && gate->threshold == -45 && gate->attack == 2 && gate->hold == 50 && gate->release == 100);
    CHECK(engine_config(engine, gate, "attack", attack));
    CHECK(engine_config(engine, gate, "hold", hold));
    CHECK(engine_config(engine, gate, "release", release));
    CHECK(engine_set_board(engine, (size_t[]){NOISE_GATE}, 1));
    feed(engine, 0, (size_t)rate / 20); // Finish the board-change crossfade.
    return engine;
}

static void check_rate(int rate)
{
    Engine *engine = new_gate(rate, 2, 50, 100);
    Pedal *gate = engine_find(engine, "noise-gate");
    CHECK(!engine_config(engine, gate, "threshold", -81));
    CHECK(!engine_config(engine, gate, "threshold", 1));
    CHECK(!engine_config(engine, gate, "attack", 0));
    CHECK(!engine_config(engine, gate, "attack", 51));
    CHECK(!engine_config(engine, gate, "hold", -1));
    CHECK(!engine_config(engine, gate, "hold", 501));
    CHECK(!engine_config(engine, gate, "release", 4));
    CHECK(!engine_config(engine, gate, "release", 1001));
    CHECK(!engine_config(engine, gate, "threshold", NAN));
    CHECK(!engine_config(engine, gate, "attack", INFINITY));
    CHECK(!engine_config(engine, gate, "mix", .5));

    // Closed gates silence quiet noise; they do not buffer or boost a new note.
    CHECK(feed(engine, 20, (size_t)rate / 10) == 0);
    int first = feed(engine, 4000, 1);
    CHECK(first > 0 && first < 4000);
    int opened = feed(engine, 4000, (size_t)rate / 500);
    CHECK(opened > 2300 && opened < 2800); // About 63% gain after one attack time.
    CHECK(feed(engine, 4000, (size_t)rate / 50) >= 3998);

    // Once open, a signal in the hysteresis band stays audible without chatter.
    CHECK(feed(engine, 120, (size_t)rate / 2) >= 119);
    // Hold protects a note tail, then release closes smoothly onto background noise.
    CHECK(feed(engine, 20, (size_t)rate / 50) >= 19);
    int fading = feed(engine, 20, (size_t)rate / 10);
    CHECK(fading > 0 && fading < 19);
    CHECK(feed(engine, 20, (size_t)rate) == 0);
    CHECK(feed(engine, 120, (size_t)rate / 10) == 0); // Below open threshold.
    CHECK(feed(engine, -4000, (size_t)rate / 20) <= -3998);
    CHECK(feed(engine, 20, (size_t)rate) == 0);

    CHECK(engine_set_bypass(engine, gate, true));
    CHECK(feed(engine, 20, (size_t)rate / 20) == 20);
    CHECK(engine_set_bypass(engine, gate, false));
    CHECK(feed(engine, 20, (size_t)rate / 20) == 0);
    // Global bypass intentionally passes the clean input too.
    engine->target = 0;
    CHECK(feed(engine, 20, (size_t)rate / 20) == 20);
    engine_free(engine);
    free(engine);

    // A longer attack must open more slowly; hold remains independent of release.
    engine = new_gate(rate, 50, 200, 5);
    int slow = feed(engine, 4000, (size_t)rate / 40);
    CHECK(slow > 1500 && slow < 1650);
    CHECK(feed(engine, 4000, (size_t)rate / 2) >= 3998);
    CHECK(feed(engine, 20, (size_t)rate * 15 / 100) >= 19);
    CHECK(feed(engine, 20, (size_t)rate * 3 / 10) == 0);
    engine_free(engine);
    free(engine);

    // The tuner still hears dry input when the gate suppresses the entire note.
    engine = new_gate(rate, 2, 50, 100);
    CHECK(engine_config(engine, engine_find(engine, "noise-gate"), "threshold", -10));
    feed(engine, 0, (size_t)rate / 20);
    int16_t input[128], output[128];
    size_t frame = 0;
    while(frame < (size_t)rate / 3) {
        for(size_t i = 0; i < 128; ++i)
            input[i] = (int16_t)lround(1000 * sin(2 * 3.14159265358979323846 * 440 * (frame + i) / rate));
        engine_process(engine, input, output, 128);
        for(size_t i = 0; i < 128; ++i) CHECK(output[i] == 0);
        frame += 128;
    }
    CHECK(engine->tuner.note == 69 && fabs(engine->tuner.frequency - 440) < 2);
    engine_free(engine);
    free(engine);
}

int main(void)
{
    check_rate(8000);
    check_rate(48000);
    check_rate(192000);
    puts("Noise gate suppression, attack, hold, release, hysteresis, polarity, validation and bypass passed.");
    return 0;
}
