#include "pedal.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define PI 3.14159265358979323846

static int16_t pcm16(double value)
{
    long rounded = lrint(value);
    if(rounded > 32767) rounded = 32767;
    if(rounded < -32768) rounded = -32768;
    return (int16_t)rounded;
}

static void defaults(Pedal *pedal, PedalKind kind, int rate)
{
    static const char *ids[] = {"overdrive", "fuzz", "delay", "tremolo", "chorus", "limiter", "noise-gate"};
    static const char *names[] = {"Overdrive", "Fuzz", "Delay", "Tremolo", "Chorus", "Limiter", "Noise Gate"};
    memset(pedal, 0, sizeof(*pedal));
    pedal->kind = kind;
    pedal->sample_rate = rate;
    strcpy(pedal->id, ids[kind]);
    strcpy(pedal->name, names[kind]);
    if(kind == OVERDRIVE || kind == FUZZ) {
        pedal->drive = kind == OVERDRIVE ? 20 : 15;
        pedal->tone = kind == OVERDRIVE ? 3000 : 2500;
        pedal->level = kind == OVERDRIVE ? .5 : .45;
        pedal->mix = 1;
        pedal->alpha = 1 - exp(-2 * PI * pedal->tone / rate);
    } else if(kind == DELAY) {
        pedal->time = 300;
        pedal->feedback = .35;
        pedal->mix = .35;
        pedal->ring_size = (size_t)rate * 2;
    } else if(kind == TREMOLO) {
        pedal->rate = 5;
        pedal->depth = .7;
    } else if(kind == CHORUS) {
        pedal->rate = 1.2;
        pedal->depth = .5;
        pedal->mix = .5;
        pedal->ring_size = (size_t)lround(rate * .06);
    } else if(kind == LIMITER) {
        pedal->ceiling = -1;
        pedal->release = 80;
        pedal->limiter_gain = 1;
    } else if(kind == NOISE_GATE) {
        pedal->threshold = -45;
        pedal->attack = 2;
        pedal->hold = 50;
        pedal->release = 100;
    }
    if(pedal->ring_size) pedal->ring = calloc(pedal->ring_size, sizeof(float));
}

bool engine_init(Engine *engine, int rate, size_t block, double clean_level)
{
    if(rate < 8000 || rate > 192000 || block < 16 || block > MAX_BLOCK ||
       !isfinite(clean_level) || clean_level < 0 || clean_level > 1) return false;
    memset(engine, 0, sizeof(*engine));
    engine->rate = rate;
    engine->block = block;
    engine->clean_level = clean_level;
    engine->amount = engine->wet = engine->target = 1;
    engine->enabled = true;
    strcpy(engine->switches[0], "slot-1");
    strcpy(engine->switches[1], "slot-2");
    strcpy(engine->switches[2], "slot-3");
    engine->fade_samples = (size_t)rate / 100;
    engine->pedal_count = BUILTIN_COUNT;
    for(size_t i = 0; i < BUILTIN_COUNT; ++i) {
        defaults(&engine->pedals[i], (PedalKind)i, rate);
        if(engine->pedals[i].ring_size && !engine->pedals[i].ring) {
            engine_free(engine);
            return false;
        }
    }
    engine->active[0] = 0;
    engine->active_count = 1;
    tuner_init(&engine->tuner, rate, &engine->midi);
    return true;
}

void pedal_free(Pedal *pedal)
{
    if(pedal->instance) {
        lilv_instance_deactivate(pedal->instance);
        lilv_instance_free(pedal->instance);
    }
    free(pedal->ring);
    pedal->instance = NULL;
    pedal->ring = NULL;
}

void engine_free(Engine *engine)
{
    for(size_t i = 0; i < engine->previous_count; ++i) pedal_free(&engine->previous[i]);
    for(size_t i = 0; i < engine->pedal_count; ++i) pedal_free(&engine->pedals[i]);
    if(engine->world) lilv_world_free(engine->world);
    engine->world = NULL;
}

Pedal *engine_find(Engine *engine, const char *id)
{
    for(size_t i = 0; i < engine->pedal_count; ++i)
        if(strcmp(engine->pedals[i].id, id) == 0) return &engine->pedals[i];
    return NULL;
}

bool pedal_clone(Pedal *destination, const Pedal *source)
{
    *destination = *source;
    destination->ring = NULL;
    destination->instance = NULL;
    if(source->ring) {
        destination->ring = malloc(source->ring_size * sizeof(float));
        if(!destination->ring) return false;
        memcpy(destination->ring, source->ring, source->ring_size * sizeof(float));
    }
    if(source->instance && !lv2_clone(destination, source)) {
        pedal_free(destination);
        return false;
    }
    return true;
}

static bool snapshot(Engine *engine)
{
    for(size_t i = 0; i < engine->previous_count; ++i) pedal_free(&engine->previous[i]);
    engine->previous_count = 0;
    engine->transition = false;
    if(!engine->enabled && engine->wet == 0) return true;
    for(size_t i = 0; i < engine->active_count; ++i) {
        if(!pedal_clone(&engine->previous[i], &engine->pedals[engine->active[i]])) {
            for(size_t j = 0; j < i; ++j) pedal_free(&engine->previous[j]);
            return false;
        }
        engine->previous_count++;
    }
    engine->fade_position = 0;
    engine->transition = true;
    return true;
}

bool engine_set_board(Engine *engine, const size_t *indices, size_t count)
{
    if(count > MAX_ACTIVE) return false;
    for(size_t i = 0; i < count; ++i) {
        if(indices[i] >= engine->pedal_count) return false;
        for(size_t j = 0; j < i; ++j) if(indices[i] == indices[j]) return false;
    }
    if(count == engine->active_count &&
       (count == 0 || memcmp(indices, engine->active, count * sizeof(*indices)) == 0)) {
        return true;
    }
    if(!snapshot(engine)) return false;
    if(count) memcpy(engine->active, indices, count * sizeof(*indices));
    engine->active_count = count;
    return true;
}

bool engine_set_bypass(Engine *engine, Pedal *pedal, bool bypassed)
{
    if(!pedal) return false;
    if(pedal->bypassed == bypassed) return true;
    bool active = false;
    for(size_t i = 0; i < engine->active_count; ++i)
        if(pedal == &engine->pedals[engine->active[i]]) active = true;
    if(active && engine->wet > 0 && !snapshot(engine)) return false;
    pedal->bypassed = bypassed;
    return true;
}

static double *builtin_field(Pedal *pedal, const char *name, int rate, ParameterInfo *info)
{
    double minimum = 0, maximum = 1, step = .01, *field = NULL;
    if(strcmp(pedal->id, "octave") == 0 && strcmp(name, "mix") == 0) field = &pedal->mix;
    else if(strcmp(name, "drive") == 0 && (pedal->kind == OVERDRIVE || pedal->kind == FUZZ)) {
        field = &pedal->drive; minimum = 1; maximum = 100; step = 1;
    } else if(strcmp(name, "tone") == 0 && (pedal->kind == OVERDRIVE || pedal->kind == FUZZ)) {
        field = &pedal->tone; minimum = 100; maximum = rate / 2.0 - 1; step = 100;
    } else if(strcmp(name, "level") == 0 && (pedal->kind == OVERDRIVE || pedal->kind == FUZZ)) field = &pedal->level;
    else if(strcmp(name, "mix") == 0 && (pedal->kind == OVERDRIVE || pedal->kind == DELAY || pedal->kind == CHORUS)) field = &pedal->mix;
    else if(strcmp(name, "time") == 0 && pedal->kind == DELAY) {
        field = &pedal->time; minimum = 20; maximum = 1500; step = 10;
    } else if(strcmp(name, "feedback") == 0 && pedal->kind == DELAY) {
        field = &pedal->feedback; maximum = .9;
    } else if(strcmp(name, "rate") == 0 && (pedal->kind == TREMOLO || pedal->kind == CHORUS)) {
        field = &pedal->rate; minimum = .1; maximum = pedal->kind == TREMOLO ? 20 : 5; step = .1;
    } else if(strcmp(name, "depth") == 0 && (pedal->kind == TREMOLO || pedal->kind == CHORUS)) field = &pedal->depth;
    else if(strcmp(name, "ceiling") == 0 && pedal->kind == LIMITER) {
        field = &pedal->ceiling; minimum = -36; maximum = 0; step = 1;
    } else if(strcmp(name, "release") == 0 && (pedal->kind == LIMITER || pedal->kind == NOISE_GATE)) {
        field = &pedal->release; minimum = 5; maximum = 1000; step = 10;
    } else if(strcmp(name, "threshold") == 0 && pedal->kind == NOISE_GATE) {
        field = &pedal->threshold; minimum = -80; maximum = 0; step = 1;
    } else if(strcmp(name, "attack") == 0 && pedal->kind == NOISE_GATE) {
        field = &pedal->attack; minimum = 1; maximum = 50; step = 1;
    } else if(strcmp(name, "hold") == 0 && pedal->kind == NOISE_GATE) {
        field = &pedal->hold; minimum = 0; maximum = 500; step = 10;
    }
    if(field) *info = (ParameterInfo){.value = *field, .minimum = minimum, .maximum = maximum,
                                    .step = step, .has_minimum = true, .has_maximum = true};
    return field;
}

bool engine_parameter_info(Engine *engine, Pedal *pedal, const char *name, ParameterInfo *info)
{
    if(!pedal || !name || !info) return false;
    if(builtin_field(pedal, name, engine->rate, info)) return true;
    if(pedal->kind != LV2) return false;
    for(size_t i = 0; i < pedal->control_count; ++i) {
        ControlPort *port = &pedal->controls[i];
        if(!port->input || strcmp(port->symbol, name) != 0) continue;
        double step = port->has_minimum && port->has_maximum ?
                      (port->maximum - port->minimum) / 100 : .01;
        if(!isfinite(step) || step <= 0) step = .01;
        if(port->integer) step = fmax(1, round(step));
        if(port->toggled) step = 1;
        *info = (ParameterInfo){.value = port->value, .minimum = port->minimum,
            .maximum = port->maximum, .step = step,
            .has_minimum = port->has_minimum, .has_maximum = port->has_maximum};
        if(port->toggled) {
            info->minimum = 0; info->maximum = 1;
            info->has_minimum = info->has_maximum = true;
        }
        return true;
    }
    return false;
}

bool engine_config(Engine *engine, Pedal *pedal, const char *name, double value)
{
    ParameterInfo info;
    if(!isfinite(value) || !engine_parameter_info(engine, pedal, name, &info) ||
       (info.has_minimum && value < info.minimum) ||
       (info.has_maximum && value > info.maximum)) return false;
    double *field = builtin_field(pedal, name, engine->rate, &info);
    ControlPort *port = NULL;
    if(!field) {
        for(size_t i = 0; i < pedal->control_count; ++i)
            if(pedal->controls[i].input && strcmp(pedal->controls[i].symbol, name) == 0) port = &pedal->controls[i];
        if(!port) return false;
    }
    if(info.value == value) return true;
    bool active = false;
    for(size_t i = 0; i < engine->active_count; ++i)
        if(pedal == &engine->pedals[engine->active[i]]) active = true;
    if(active && engine->wet > 0 && !snapshot(engine)) return false;
    if(port) port->value = (float)value;
    else *field = value;
    if(field && strcmp(name, "tone") == 0) pedal->alpha = 1 - exp(-2 * PI * value / engine->rate);
    return true;
}

bool engine_encoder_assign_at(Engine *engine, unsigned index, const char *id, const char *parameter)
{
    if(index >= ENCODER_COUNT) return false;
    EncoderBinding *binding = &engine->encoders[index];
    ParameterInfo info;
    if(!id || !parameter || strlen(id) >= sizeof(binding->pedal) ||
       strlen(parameter) >= sizeof(binding->parameter) ||
       !engine_parameter_info(engine, engine_find(engine, id), parameter, &info)) return false;
    strcpy(binding->pedal, id);
    strcpy(binding->parameter, parameter);
    return true;
}

bool engine_encoder_turn_at(Engine *engine, unsigned index, int steps)
{
    if(index >= ENCODER_COUNT) return false;
    EncoderBinding *binding = &engine->encoders[index];
    Pedal *pedal = engine_find(engine, binding->pedal);
    ParameterInfo info;
    if(steps < -1000 || steps > 1000 ||
       !engine_parameter_info(engine, pedal, binding->parameter, &info)) return false;
    if(!steps) return true;
    double value = info.value + steps * info.step;
    if(strcmp(pedal->id, "octave") == 0 && strcmp(binding->parameter, "pitch") == 0) {
        int index = info.value < .75 ? 0 : info.value > 1.5 ? 2 : 1;
        index += steps;
        if(index < 0) index = 0;
        if(index > 2) index = 2;
        value = (double[]){.5, 1, 2}[index];
    } else if(pedal->kind == LV2) {
        for(size_t i = 0; i < pedal->control_count; ++i) {
            ControlPort *port = &pedal->controls[i];
            if(strcmp(port->symbol, binding->parameter) != 0) continue;
            if(port->enumeration && !lv2_encoder_choice(pedal, port, steps, &value)) return false;
            if(port->toggled && steps) value = steps > 0 ? 1 : 0;
            else if(port->integer) value = round(value);
        }
    }
    if(info.has_minimum) value = fmax(info.minimum, value);
    if(info.has_maximum) value = fmin(info.maximum, value);
    return engine_config(engine, pedal, binding->parameter, value);
}

bool engine_encoder_press_at(Engine *engine, unsigned index)
{
    if(index >= ENCODER_COUNT) return false;
    EncoderBinding *binding = &engine->encoders[index];
    Pedal *pedal = engine_find(engine, binding->pedal);
    return pedal && engine_set_bypass(engine, pedal, !pedal->bypassed);
}

/* Legacy commands address the first physical encoder. */
bool engine_encoder_assign(Engine *engine, const char *id, const char *parameter)
{ return engine_encoder_assign_at(engine, 0, id, parameter); }
bool engine_encoder_turn(Engine *engine, int steps)
{ return engine_encoder_turn_at(engine, 0, steps); }
bool engine_encoder_press(Engine *engine)
{ return engine_encoder_press_at(engine, 0); }

static void process_builtin(Engine *engine, Pedal *pedal, const int16_t *input, int16_t *output, size_t count)
{
    const size_t size = pedal->ring_size;
    const double normalization = pedal->kind == OVERDRIVE ? tanh(pedal->drive) : 1;
    const double ceiling = pedal->kind == LIMITER ? pow(10, pedal->ceiling / 20) : 1;
    const double release = pedal->kind == LIMITER || pedal->kind == NOISE_GATE ?
                           exp(-1000 / (pedal->release * engine->rate)) : 0;
    const double threshold = pedal->kind == NOISE_GATE ? pow(10, pedal->threshold / 20) : 0;
    const double attack = pedal->kind == NOISE_GATE ? exp(-1000 / (pedal->attack * engine->rate)) : 0;
    const double detector_release = pedal->kind == NOISE_GATE ? exp(-100.0 / engine->rate) : 0;
    const size_t hold_samples = pedal->kind == NOISE_GATE ? (size_t)lround(pedal->hold * engine->rate / 1000) : 0;
    size_t delay_samples = 0;
    if(pedal->kind == DELAY) {
        delay_samples = (size_t)lround(pedal->time * engine->rate / 1000);
        if(delay_samples < 1) delay_samples = 1;
    }
    for(size_t i = 0; i < count; ++i) {
        float dry = (float)input[i] / 32768.0f;
        double result = dry;
        switch(pedal->kind) {
        case OVERDRIVE: {
            float distorted = tanhf(dry * (float)pedal->drive) / (float)normalization;
            pedal->filter += pedal->alpha * ((double)distorted - pedal->filter);
            result = ((1 - pedal->mix) * dry + pedal->mix * pedal->filter) * pedal->level;
            break;
        }
        case FUZZ: {
            float clipped = fminf(.35f, fmaxf(-.35f, dry * (float)pedal->drive)) / .35f;
            pedal->filter += pedal->alpha * ((double)clipped - pedal->filter);
            result = pedal->filter * pedal->level;
            break;
        }
        case DELAY: {
            float wet = pedal->ring[(pedal->position + size - delay_samples) % size];
            result = dry * (1 - pedal->mix) + wet * pedal->mix;
            pedal->ring[pedal->position] = (float)(dry + wet * pedal->feedback);
            pedal->position = (pedal->position + 1) % size;
            break;
        }
        case TREMOLO: {
            double gain = 1 - pedal->depth * (1 - sin(2 * PI * pedal->phase)) / 2;
            result = (double)input[i] * gain / 32767.0;
            pedal->phase = fmod(pedal->phase + pedal->rate / engine->rate, 1);
            break;
        }
        case CHORUS: {
            double delay = (12 + 8 * pedal->depth * sin(2 * PI * pedal->phase)) * engine->rate / 1000;
            double position = (double)pedal->position - delay;
            long low = (long)floor(position);
            double fraction = position - low;
            size_t a = (size_t)((low % (long)size + (long)size) % (long)size);
            size_t b = (a + 1) % size;
            double wet = pedal->ring[a] * (1 - fraction) + pedal->ring[b] * fraction;
            result = dry * (1 - pedal->mix) + wet * pedal->mix;
            pedal->ring[pedal->position] = dry;
            pedal->position = (pedal->position + 1) % size;
            pedal->phase = fmod(pedal->phase + pedal->rate / engine->rate, 1);
            break;
        }
        case LIMITER: {
            // Instant attack catches the current sample; release adds no buffering.
            double peak = fabs(dry);
            double target = peak > ceiling ? ceiling / peak : 1;
            if(target < pedal->limiter_gain) pedal->limiter_gain = target;
            else pedal->limiter_gain = target + release * (pedal->limiter_gain - target);
            result = fmax(-ceiling, fmin(ceiling, dry * pedal->limiter_gain));
            break;
        }
        case NOISE_GATE: {
            // Peak detection, 6 dB hysteresis, and hold prevent chatter at zero crossings.
            pedal->gate_envelope = fmax(fabs(dry), pedal->gate_envelope * detector_release);
            if(pedal->gate_envelope >= threshold) {
                pedal->gate_open = true;
                pedal->gate_hold = hold_samples;
            } else if(pedal->gate_open) {
                if(pedal->gate_envelope >= threshold * .5) pedal->gate_hold = hold_samples;
                else if(pedal->gate_hold) pedal->gate_hold--;
                else pedal->gate_open = false;
            }
            double target = pedal->gate_open ? 1 : 0;
            double coefficient = pedal->gate_open ? attack : release;
            pedal->gate_gain = target + coefficient * (pedal->gate_gain - target);
            result = dry * pedal->gate_gain;
            break;
        }
        case LV2: break;
        }
        output[i] = pcm16(result * 32767);
    }
}

static void process_chain(Engine *engine, Pedal *pedals, const size_t *indices, size_t count,
                          const int16_t *input, int16_t *output, size_t frames, bool previous)
{
    if(!count) {
        for(size_t i = 0; i < frames; ++i) output[i] = pcm16(input[i] * engine->clean_level);
        return;
    }
    const int16_t *source = input;
    for(size_t i = 0; i < count; ++i) {
        int16_t *destination = i == count - 1 ? output : (i & 1 ? engine->scratch_b : engine->scratch_a);
        Pedal *pedal = previous ? &pedals[i] : &pedals[indices[i]];
        if(pedal->bypassed) memmove(destination, source, frames * sizeof(*destination));
        else if(pedal->kind == LV2) lv2_process(engine, pedal, source, destination, frames);
        else process_builtin(engine, pedal, source, destination, frames);
        source = destination;
    }
}

void engine_process(Engine *engine, const int16_t *input, int16_t *output, size_t count)
{
    if(count > MAX_BLOCK) return;
    tuner_process(&engine->tuner, input, count);
    process_chain(engine, engine->pedals, engine->active, engine->active_count,
                  input, output, count, false);
    if(engine->transition)
        process_chain(engine, engine->previous, NULL, engine->previous_count,
                      input, engine->old, count, true);
    for(size_t i = 0; i < count; ++i) {
        double dirty = output[i];
        if(engine->transition) {
            double progress = (double)(engine->fade_position + i + 1) / engine->fade_samples;
            if(progress > 1) progress = 1;
            dirty = engine->old[i] * (1 - progress) + dirty * progress;
        }
        double clean = input[i] * engine->clean_level;
        if(engine->wet < engine->target) engine->wet = fmin(engine->target, engine->wet + 1.0 / engine->fade_samples);
        else if(engine->wet > engine->target) engine->wet = fmax(engine->target, engine->wet - 1.0 / engine->fade_samples);
        output[i] = pcm16(clean * (1 - engine->wet) + dirty * engine->wet);
    }
    if(engine->transition) {
        engine->fade_position += count;
        if(engine->fade_position >= engine->fade_samples) {
            for(size_t i = 0; i < engine->previous_count; ++i) pedal_free(&engine->previous[i]);
            engine->previous_count = 0;
            engine->transition = false;
        }
    }
}
