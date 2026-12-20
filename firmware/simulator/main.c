#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <curl/curl.h>

#include "dashboard.h"
#include "zenmux_live.h"

static SDL_Thread *refresh_thread;
static SDL_atomic_t refresh_done;
static bool has_snapshot;
static zenmux_fetch_status_t result;
static dashboard_snapshot_t snapshot;

static int fetch_snapshot(void *context)
{
    (void)context;
    result = zenmux_fetch(&snapshot);
    SDL_AtomicSet(&refresh_done, 1);
    return 0;
}

static void request_refresh(void)
{
    if (refresh_thread) {
        return;
    }
    SDL_AtomicSet(&refresh_done, 0);
    refresh_thread = SDL_CreateThread(fetch_snapshot, "ZenMux refresh", NULL);
    dashboard_set_live_status(refresh_thread ? DASHBOARD_LIVE_REFRESHING
                              : has_snapshot ? DASHBOARD_LIVE_STALE : DASHBOARD_LIVE_ERROR, NULL);
}

static void finish_refresh(void)
{
    if (!refresh_thread || !SDL_AtomicGet(&refresh_done)) {
        return;
    }
    SDL_WaitThread(refresh_thread, NULL);
    refresh_thread = NULL;
    if (result == ZENMUX_FETCH_FAILED) {
        dashboard_set_live_status(has_snapshot ? DASHBOARD_LIVE_STALE : DASHBOARD_LIVE_ERROR, NULL);
    } else {
        has_snapshot = true;
        dashboard_set_live_status(result == ZENMUX_FETCH_OK ? DASHBOARD_LIVE_READY : DASHBOARD_LIVE_PARTIAL, &snapshot);
    }
}

int main(int argc, char **argv)
{
    int32_t width = 480, height = 480;
    const char *title = "ZenGadget | 2.8C LCD (480 x 480)";
    bool live = false;
    bool square_amoled = false;
    bool selected_board = false;
    for (int index = 1; index < argc; ++index) {
        if (!live && strcmp(argv[index], "--live") == 0) {
            live = true;
        } else if (!selected_board && strcmp(argv[index], "lcd-2.8c") == 0) {
            selected_board = true;
        } else if (!selected_board && (strcmp(argv[index], "amoled-1.75c") == 0 ||
                                      strcmp(argv[index], "amoled-1.75b") == 0)) {
            width = height = 466;
            title = "ZenGadget | 1.75-inch AMOLED (466 x 466)";
            selected_board = true;
        } else if (!selected_board && strcmp(argv[index], "amoled-1.8-v2") == 0) {
            width = 368;
            height = 448;
            title = "ZenGadget | 1.8-inch AMOLED V2 (368 x 448)";
            selected_board = true;
        } else if (!selected_board && strcmp(argv[index], "amoled-2.16") == 0) {
            title = "ZenGadget | 2.16-inch AMOLED (480 x 480)";
            square_amoled = true;
            selected_board = true;
        } else {
            fprintf(stderr, "Usage: %s [lcd-2.8c|amoled-1.75c|amoled-1.75b|amoled-1.8-v2|amoled-2.16] [--live]\n", argv[0]);
            return EXIT_FAILURE;
        }
    }
    if (live) {
        const char *key = getenv("ZENMUX_PLATFORM_KEY");
        if (!key || !*key) {
            fprintf(stderr, "Live mode requires ZENMUX_PLATFORM_KEY in the launching shell.\n");
            return EXIT_FAILURE;
        }
        if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK) {
            fprintf(stderr, "Could not initialize HTTPS for live mode.\n");
            return EXIT_FAILURE;
        }
    }

    SDL_SetMainReady();
    lv_init();
    lv_display_t *display = lv_sdl_window_create(width, height);
    if (!display) {
        fprintf(stderr, "Could not open the simulator window: %s\n", SDL_GetError());
        return EXIT_FAILURE;
    }
    lv_sdl_window_set_title(display, title);
    lv_sdl_window_set_resizeable(display, false);
    lv_indev_t *mouse = lv_sdl_mouse_create();
    if (!mouse) {
        fprintf(stderr, "Could not initialize mouse input\n");
        return EXIT_FAILURE;
    }
    lv_indev_set_display(mouse, display);
    if (square_amoled) dashboard_use_square_amoled();
    if (live) {
        dashboard_create_live(display, request_refresh);
    } else {
        dashboard_create(display);
        if (square_amoled || height > width) dashboard_set_battery(62, false);
    }

    while (true) {
        finish_refresh();
        uint32_t delay = lv_timer_handler();
        SDL_Delay(delay > 5 ? 5 : delay + 1);
    }
}
