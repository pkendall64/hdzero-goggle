// Drives the emulator from a text file, for repeatable UI checks.
//
// One command per line, '#' starts a comment:
//   up [n], down [n]   roll the dial, using the same directions as the firmware
//   click, press       short and long press of the dial
//   right, rightlong   short and long press of the right button
//   wait <ms>          let the UI run
//   shot <name>        save the current frame as <name>.bmp
//   snap <name>        the same without waiting, for animations and progress bars
//   quit               exit the emulator (implied at the end of the script)

#include "emu_script.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <lvgl/lvgl.h>

#include "SDLaccess.h"
#include "core/common.hh"

#define KEY_SETTLE_MS  150
#define LONG_PRESS_MS  700
#define SHOT_SETTLE_MS 500

// guarded by lvgl_mutex
static const void *frame_pixels = NULL;
static int frame_width, frame_height, frame_stride;

void emu_script_frame(const void *pixels, int width, int height, int stride) {
    frame_pixels = pixels;
    frame_width = width;
    frame_height = height;
    frame_stride = stride;
}

static void send_key(uint32_t type, SDL_Keycode sym) {
    SDL_Event event;
    memset(&event, 0, sizeof(event));
    event.type = type;
    event.key.keysym.sym = sym;

    SDL_LockMutex(global_sdl_mutex);
    SDL_PushEvent(&event);
    SDL_UnlockMutex(global_sdl_mutex);
}

static void tap_key(SDL_Keycode sym, int hold_ms) {
    send_key(SDL_KEYDOWN, sym);
    usleep(hold_ms * 1000);
    send_key(SDL_KEYUP, sym);
    usleep(KEY_SETTLE_MS * 1000);
}

// Warning icons are flashing GIFs. Put them on their first frame, so that
// screenshots do not depend on when they are taken.
static lv_obj_tree_walk_res_t rewind_gif(lv_obj_t *obj, void *user_data) {
    if (lv_obj_check_type(obj, &lv_gif_class)) {
        lv_gif_t *gif = (lv_gif_t *)obj;
        if (gif->gif) {
            gd_rewind(gif->gif);
            gd_get_frame(gif->gif);
            gd_render_frame(gif->gif, gif->gif->canvas);
            lv_img_cache_invalidate_src(&gif->imgdsc);
            lv_obj_invalidate(obj);
        }
    }
    return LV_OBJ_TREE_WALK_NEXT;
}

static bool save_frame(const char *name, int settle_ms) {
    char path[256];
    bool ok = false;
    snprintf(path, sizeof(path), "%s.bmp", name);

    // Blocking work, such as a channel scan or a video mode switch, holds the
    // mutex. Wait for it to finish, then give the UI time to settle.
    bool locked = true;
    if (settle_ms) {
        pthread_mutex_lock(&lvgl_mutex);
        pthread_mutex_unlock(&lvgl_mutex);
        usleep(settle_ms * 1000);
        pthread_mutex_lock(&lvgl_mutex);
    } else {
        // Do not wait for blocking work, but save what it shows, such as its progress
        locked = pthread_mutex_trylock(&lvgl_mutex) == 0;
    }

    if (locked) {
        lv_obj_tree_walk(lv_scr_act(), rewind_gif, NULL);
        lv_refr_now(NULL);
    }
    if (frame_pixels) {
        SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormatFrom(
            (void *)frame_pixels, frame_width, frame_height, 32, frame_stride, SDL_PIXELFORMAT_RGB888);
        if (surface) {
            ok = SDL_SaveBMP(surface, path) == 0;
            SDL_FreeSurface(surface);
        }
    }
    if (locked) {
        pthread_mutex_unlock(&lvgl_mutex);
    }
    return ok;
}

static void *script_thread(void *arg) {
    FILE *fp = arg;
    char line[256];
    int line_no = 0;

    while (g_init_done != 1)
        usleep(10 * 1000);
    usleep(500 * 1000);

    while (fgets(line, sizeof(line), fp)) {
        char cmd[32] = "", param[200] = "";
        line_no++;
        line[strcspn(line, "#\r\n")] = 0;
        if (sscanf(line, "%31s %199s", cmd, param) < 1)
            continue;

        const int count = param[0] ? atoi(param) : 1;
        if (!strcmp(cmd, "up")) {
            for (int i = 0; i < count; i++)
                tap_key(SDLK_s, 0);
        } else if (!strcmp(cmd, "down")) {
            for (int i = 0; i < count; i++)
                tap_key(SDLK_w, 0);
        } else if (!strcmp(cmd, "click")) {
            tap_key(SDLK_d, 0);
        } else if (!strcmp(cmd, "press")) {
            tap_key(SDLK_d, LONG_PRESS_MS);
        } else if (!strcmp(cmd, "right")) {
            tap_key(SDLK_a, 0);
        } else if (!strcmp(cmd, "rightlong")) {
            tap_key(SDLK_a, LONG_PRESS_MS);
        } else if (!strcmp(cmd, "wait")) {
            usleep(count * 1000);
        } else if ((!strcmp(cmd, "shot") || !strcmp(cmd, "snap")) && param[0]) {
            if (!save_frame(param, !strcmp(cmd, "shot") ? SHOT_SETTLE_MS : 0)) {
                fprintf(stderr, "emu_script: line %d: could not save %s\n", line_no, param);
                _exit(1);
            }
        } else if (!strcmp(cmd, "quit")) {
            break;
        } else {
            fprintf(stderr, "emu_script: line %d: bad command: %s\n", line_no, line);
            _exit(1);
        }
    }

    fclose(fp);
    fflush(NULL);
    // Other threads are still running, so skip the exit handlers.
    _exit(0);
}

void emu_script_start(void) {
    const char *path = getenv("HDZ_EMU_SCRIPT");
    pthread_t pid;

    if (!path || !path[0])
        return;

    FILE *fp = fopen(path, "r");
    if (!fp) {
        fprintf(stderr, "emu_script: cannot open %s\n", path);
        exit(1);
    }
    pthread_create(&pid, NULL, script_thread, fp);
    pthread_detach(pid);
}
