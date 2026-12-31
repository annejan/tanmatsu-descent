// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Do a gamepad's short presses reach the game? The port's own way from the USB
// report to the SDL event (badge_hid_host.c, usb_hid.c, sdl12_events.c) on a
// PC, with a clock and a player. The game's part is what event_poll() and
// event_flush() of common/arch/sdl/event.cpp do, with the change that
// components/dxx/CMakeLists.txt makes in event_flush().

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../components/badge_hid/src/badge_hid_host.c"
#define TAG usb_hid_tag  // each file has its own
#include "../components/dxx/port/usb_hid.c"
#include "../components/dxx/port/sdl12_events.c"

// ---- What the port calls ---------------------------------------------------------

static int clock_ms = 1000;
int64_t esp_timer_get_time(void) { return (int64_t)clock_ms * 1000; }

static gamepad_report_t next_report;
gamepad_report_t handle_gamepad_event(const uint8_t* const data, const int length)
{
    (void)data, (void)length;
    return next_report;
}
esp_err_t bsp_input_get_queue(QueueHandle_t* queue) { *queue = (QueueHandle_t)1; return ESP_OK; }
BaseType_t xQueueReceive(QueueHandle_t q, void* item, TickType_t time) { (void)q, (void)item, (void)time; return 0; }
BaseType_t xQueueSend(QueueHandle_t q, const void* item, TickType_t time) { (void)q, (void)item, (void)time; return 1; }
void dxx_tanmatsu_toggle_fps(void) {}
void dxx_tanmatsu_quit(void) {}
bool dxx_pad_opens_menu(unsigned button) { (void)button; return false; }
void sdl12_video_size(int* w, int* h) { *w = 800; *h = 480; }
SDL_GrabMode SDL_WM_GrabInput(SDL_GrabMode mode) { return mode; }
void SDL_SetError(const char* format, ...) { (void)format; }
void audio_set_volume(int percent) { (void)percent; }
int  audio_get_volume(void) { return 0; }

// ---- The player ------------------------------------------------------------------

// Down at `at`: a, b (buttons 1 and 2), u and d (d-pad), D (left stick down),
// h (left stick half way up),
// r (right stick half way right, which is no press)
typedef struct {
    int         at;
    const char* down;
} move_t;
static const move_t* moves;
static int           n_moves, next_move, started_ms;

static void report(const char* down)
{
    static const uint8_t data[8];
    next_report = (gamepad_report_t){.lx = 128, .ly = 128, .rx = 128, .ry = 128, .valid = true};
    next_report.usage_buttons = (strchr(down, 'a') != NULL) | (strchr(down, 'b') != NULL) << 1;
    next_report.dpad_up       = strchr(down, 'u') != NULL;
    next_report.dpad_down     = strchr(down, 'd') != NULL;
    if (strchr(down, 'D') != NULL) next_report.ly = 255;
    if (strchr(down, 'h') != NULL) next_report.ly = 70;
    if (strchr(down, 'r') != NULL) next_report.rx = 192;
    hid_host_generic_report_callback(data, sizeof(data));
}

static void pass(int ms)
{
    for (; ms > 0; ms--) {
        clock_ms++;
        while (next_move < n_moves && moves[next_move].at <= clock_ms - started_ms) {
            report(moves[next_move++].down);
        }
    }
}

// ---- The game --------------------------------------------------------------------

static char did[400];
static int  stick_y, page_at_a;  // page_at_a: button 1 opens a page, which is new to it

static void say(const char* what)
{
    if (strlen(did) + strlen(what) + 1 < sizeof(did)) strcat(did, what);
}

static void event_flush(void)
{
    SDL_Event events[128];
    for (;;) {
        SDL_PumpEvents();
        if (SDL_PeepEvents(events, 128, SDL_GETEVENT, SDL_ALLEVENTS) <= 0) break;
    }
}

static void event_poll(void)
{
    int page = 0, front = 0;
    while (page == front) {
        SDL_Event events[128];
        SDL_PumpEvents();
        const int n = SDL_PeepEvents(events, 128, SDL_GETEVENT, SDL_ALLEVENTS);
        if (n <= 0) break;
        for (int i = 0; i < n; i++) {
            const SDL_Event* ev = &events[i];
            if (ev->type == SDL_JOYBUTTONDOWN) {
                say(ev->jbutton.button == 0 ? "A" : "B");
                if (page_at_a && ev->jbutton.button == 0) {
                    front++;
                    event_flush();  // newmenu's window_activated
                    say("|");
                }
            } else if (ev->type == SDL_JOYBUTTONUP) {
                say(ev->jbutton.button == 0 ? "a" : "b");
            } else if (ev->type == SDL_JOYHATMOTION) {
                say(ev->jhat.value == SDL_HAT_UP ? "U" : ev->jhat.value == SDL_HAT_DOWN ? "D" : ".");
            } else if (ev->type == SDL_JOYAXISMOTION && ev->jaxis.axis == 1) {
                const int y = ev->jaxis.value / 256 > 38 ? 1 : ev->jaxis.value / 256 < -38 ? -1 : 0;
                if (y != stick_y) say(y > 0 ? "v" : y < 0 ? "^" : "-");
                stick_y = y;
            } else if (ev->type == SDL_JOYAXISMOTION && ev->jaxis.axis == 2) {
                say(ev->jaxis.value == 0 ? "0" : ev->jaxis.value == 64 * 256 ? "R" : "?");
            }
        }
    }
}

// Frames of so many ms each, until `end`
static void frames(int ms, int end)
{
    while (clock_ms - started_ms < end) {
        event_poll();
        pass(ms);
    }
    event_poll();
}

static int failed, checks;
static void begin(const move_t* list, int n)
{
    moves = NULL, n_moves = next_move = 0;
    report("");
    pass(100);
    page_at_a = 0;
    event_poll();
    moves = list, n_moves = n, started_ms = clock_ms;
    did[0] = '\0';
}
static void check(const char* what, const char* want)
{
    checks++;
    if (strcmp(did, want) != 0) {
        printf("  %s: \"%s\", not \"%s\"\n", what, did, want);
        failed++;
    }
}
#define BEGIN(list) begin(list, sizeof(list) / sizeof(list[0]))

int main(void)
{
    started = true;  // the USB host

    static const move_t taps[] = {{20, "d"}, {60, ""}, {200, "D"}, {240, ""}, {400, "a"}, {440, ""}};
    BEGIN(taps), frames(10, 700);
    check("taps at 100 frames a second", "D.v-Aa");
    BEGIN(taps), frames(130, 700);
    check("taps at 8 frames a second", "D.v-Aa");

    static const move_t three[] = {{20, "d"}, {60, ""}, {90, "d"}, {130, ""}, {160, "d"}, {200, ""}, {230, "a"}, {270, ""}};
    BEGIN(three), frames(300, 700);
    check("three taps down and button 1 in one frame", "D.D.D.Aa");
    static const move_t twice[] = {{20, "a"}, {60, ""}, {90, "a"}, {130, ""}};
    BEGIN(twice), frames(200, 700);
    check("button 1 twice in one frame", "AaAa");
    static const move_t both[] = {{20, "a"}, {40, "ad"}, {60, "d"}, {80, ""}};
    BEGIN(both), frames(200, 700);
    check("the order of two that overlap", "ADa.");

    // A press opens a page: what was pressed before the page was there is not for it
    BEGIN(twice), page_at_a = 1, frames(200, 700);
    check("button 1 twice, and the first opens a page", "A|");
    static const move_t later[] = {{20, "a"}, {60, ""}, {250, "d"}, {290, ""}};
    BEGIN(later), page_at_a = 1, frames(200, 700);
    check("a tap while the new page is drawn", "A|D.");

    // A load of 2 s, in which the game does not look
    static const move_t load[] = {{100, "a"}, {140, ""}, {300, "d"}, {340, ""}, {900, "D"}, {940, ""}};
    BEGIN(load), pass(2000), frames(50, 2500);
    check("presses during a load", "");
    static const move_t held[] = {{100, "a"}, {2200, ""}};
    BEGIN(held), pass(2000), frames(50, 2500);
    check("a press during a load that is still held", "Aa");
    static const move_t before[] = {{20, "ad"}, {300, ""}, {600, "a"}, {640, ""}};
    BEGIN(before), pass(30), event_poll(), pass(2000), frames(50, 2500);
    check("let go during a load", "DA.a");
    static const move_t again[] = {{20, "a"}, {300, ""}, {600, "a"}, {2200, ""}};
    BEGIN(again), pass(30), event_poll(), pass(2000), frames(50, 2500);
    check("let go and pressed again during a load", "AaAa");

    // The stick from down to half way up during a load, and back to the middle
    static const move_t swing[] = {{20, "D"}, {300, "h"}, {900, ""}};
    BEGIN(swing), pass(30), event_poll(), pass(2000), frames(50, 2500);
    check("the stick to the other side during a load", "v-");

    // More than there is room for: the end is right
    static move_t many[41];
    for (int i = 0; i < 40; i++) many[i] = (move_t){10 + 5 * i, i % 2 ? "" : "u"};
    many[40] = (move_t){300, "b"};
    begin(many, 41), pass(310), frames(50, 700);
    checks++;
    if (strstr(did, ".B") == NULL) printf("  too many taps end in \"%s\"\n", did), failed++;

    // Where a stick stands is no press, and still comes
    static const move_t stick[] = {{20, "r"}, {30, "ra"}, {50, "r"}};
    BEGIN(stick), frames(100, 300);
    check("the right stick with a button", "RAa");
    did[0] = '\0', report(""), event_poll();
    check("the right stick back in the middle", "0");

    // Unplugged with a button and the d-pad down
    static const move_t plug[] = {{20, "ad"}};
    BEGIN(plug), pass(30), event_poll();
    hid_state.sequence++, hid_state.gamepad_seen = false;  // what the disconnect does
    memset((void*)&hid_state.gamepad, 0, sizeof(hid_state.gamepad));
    hid_state.gamepad.lx = hid_state.gamepad.ly = hid_state.gamepad.rx = hid_state.gamepad.ry = 128;
    changes_count = 0;
    event_poll();
    check("unplugged with something down", "DA.a");

    printf("a gamepad's short presses: %d of %d right\n", checks - failed, checks);
    return failed != 0;
}
