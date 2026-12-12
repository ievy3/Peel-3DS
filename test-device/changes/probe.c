// SPDX-License-Identifier: GPL-3.0-or-later
// Run with a non-interactive homebrew 3DSX and a fresh save directory.
#include <libretro.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned frames;
static uint64_t pixels;
static bool environment(unsigned cmd, void *data) {
    switch (cmd) {
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
        *(const char **)data = getenv("HOME");
        return true;
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
        return *(enum retro_pixel_format *)data == RETRO_PIXEL_FORMAT_XRGB8888;
    case RETRO_ENVIRONMENT_SET_VARIABLES:
    case RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS:
    case RETRO_ENVIRONMENT_SET_CONTROLLER_INFO:
        return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE: {
        struct retro_variable *v = data;
        if (!strcmp(v->key, "citra_graphics_api")) v->value = "Software";
        else if (!strcmp(v->key, "citra_use_cpu_jit")) v->value = "enabled";
        else if (!strcmp(v->key, "citra_use_shader_jit")) v->value = "enabled";
        else return false;
        return true;
    }
    default: return false;
    }
}
static void video(const void *data, unsigned w, unsigned h, size_t pitch) {
    if (!data || data == RETRO_HW_FRAME_BUFFER_VALID || !w || !h) return;
    uint64_t hash = 14695981039346656037ULL;
    for (unsigned y = 0; y < h; ++y) {
        const uint8_t *row = (const uint8_t *)data + pitch * y;
        for (unsigned x = 0; x < w * 4; ++x)
            hash = (hash ^ row[x]) * 1099511628211ULL;
    }
    pixels = hash;
    ++frames;
}
static void poll(void) {}
static int16_t input(unsigned p, unsigned d, unsigned i, unsigned id) {
    return d == RETRO_DEVICE_JOYPAD && id == RETRO_DEVICE_ID_JOYPAD_A && frames >= 42 && frames < 52;
}
static size_t audio(const int16_t *samples, size_t n) { return n; }
static void sample(int16_t left, int16_t right) {}
int main(int argc, char **argv) {
    if (argc != 2 || !getenv("HOME") || retro_api_version() != RETRO_API_VERSION) return 2;
    retro_set_environment(environment);
    retro_set_video_refresh(video);
    retro_set_input_poll(poll);
    retro_set_input_state(input);
    retro_set_audio_sample(sample);
    retro_set_audio_sample_batch(audio);
    retro_init();
    struct retro_game_info game = {.path = argv[1]};
    if (!retro_load_game(&game)) return 3;
    for (unsigned n = 1; n <= 72; ++n) {
        retro_run();
        if (n == 40 || n == 56 || n == 72)
            printf("step %u frames %u hash %016llx\n", n, frames, (unsigned long long)pixels);
    }
    retro_unload_game();
    retro_deinit();
    return frames >= 60 && pixels ? 0 : 4;
}
