// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// SDL 1.2 events for DXX-Rebirth (common/arch/sdl/event.cpp, key.cpp,
// mouse.cpp), made from the badge's keyboard.
//
// The BSP reports PC set 1 scancodes; they become SDL 1.2 key events with
// the key's character in keysym.unicode (US layout), which is where the
// game's text fields take it from. The three space bar keys:
//   left space    left Ctrl: fire primary weapon
//   middle space  space: fire secondary weapon, and a space in text
//   right space   left Alt: slide on (the arrow keys then slide the ship)
// All three can be bound to something else in the game's controls menu.
// The volume keys change the speaker volume; the power button leaves the
// game.

#include <SDL.h>

#include <string.h>

#include "audio.h"
#include "bsp/input.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "sdl12_tanmatsu.h"

typedef struct {
    uint16_t pc;
    uint16_t sym;
} scancode_map_t;

// PC set 1 (BSP) to SDL 1.2 key symbol.
static const scancode_map_t scancode_map[] = {
    {BSP_INPUT_SCANCODE_ESC, SDLK_ESCAPE},
    {BSP_INPUT_SCANCODE_1, SDLK_1},
    {BSP_INPUT_SCANCODE_2, SDLK_2},
    {BSP_INPUT_SCANCODE_3, SDLK_3},
    {BSP_INPUT_SCANCODE_4, SDLK_4},
    {BSP_INPUT_SCANCODE_5, SDLK_5},
    {BSP_INPUT_SCANCODE_6, SDLK_6},
    {BSP_INPUT_SCANCODE_7, SDLK_7},
    {BSP_INPUT_SCANCODE_8, SDLK_8},
    {BSP_INPUT_SCANCODE_9, SDLK_9},
    {BSP_INPUT_SCANCODE_0, SDLK_0},
    {BSP_INPUT_SCANCODE_MINUS, SDLK_MINUS},
    {BSP_INPUT_SCANCODE_EQUAL, SDLK_EQUALS},
    {BSP_INPUT_SCANCODE_BACKSPACE, SDLK_BACKSPACE},
    {BSP_INPUT_SCANCODE_TAB, SDLK_TAB},
    {BSP_INPUT_SCANCODE_Q, SDLK_q},
    {BSP_INPUT_SCANCODE_W, SDLK_w},
    {BSP_INPUT_SCANCODE_E, SDLK_e},
    {BSP_INPUT_SCANCODE_R, SDLK_r},
    {BSP_INPUT_SCANCODE_T, SDLK_t},
    {BSP_INPUT_SCANCODE_Y, SDLK_y},
    {BSP_INPUT_SCANCODE_U, SDLK_u},
    {BSP_INPUT_SCANCODE_I, SDLK_i},
    {BSP_INPUT_SCANCODE_O, SDLK_o},
    {BSP_INPUT_SCANCODE_P, SDLK_p},
    {BSP_INPUT_SCANCODE_LEFTBRACE, SDLK_LEFTBRACKET},
    {BSP_INPUT_SCANCODE_RIGHTBRACE, SDLK_RIGHTBRACKET},
    {BSP_INPUT_SCANCODE_ENTER, SDLK_RETURN},
    {BSP_INPUT_SCANCODE_LEFTCTRL, SDLK_LCTRL},
    {BSP_INPUT_SCANCODE_A, SDLK_a},
    {BSP_INPUT_SCANCODE_S, SDLK_s},
    {BSP_INPUT_SCANCODE_D, SDLK_d},
    {BSP_INPUT_SCANCODE_F, SDLK_f},
    {BSP_INPUT_SCANCODE_G, SDLK_g},
    {BSP_INPUT_SCANCODE_H, SDLK_h},
    {BSP_INPUT_SCANCODE_J, SDLK_j},
    {BSP_INPUT_SCANCODE_K, SDLK_k},
    {BSP_INPUT_SCANCODE_L, SDLK_l},
    {BSP_INPUT_SCANCODE_SEMICOLON, SDLK_SEMICOLON},
    {BSP_INPUT_SCANCODE_APOSTROPHE, SDLK_QUOTE},
    {BSP_INPUT_SCANCODE_GRAVE, SDLK_BACKQUOTE},
    {BSP_INPUT_SCANCODE_LEFTSHIFT, SDLK_LSHIFT},
    {BSP_INPUT_SCANCODE_BACKSLASH, SDLK_BACKSLASH},
    {BSP_INPUT_SCANCODE_Z, SDLK_z},
    {BSP_INPUT_SCANCODE_X, SDLK_x},
    {BSP_INPUT_SCANCODE_C, SDLK_c},
    {BSP_INPUT_SCANCODE_V, SDLK_v},
    {BSP_INPUT_SCANCODE_B, SDLK_b},
    {BSP_INPUT_SCANCODE_N, SDLK_n},
    {BSP_INPUT_SCANCODE_M, SDLK_m},
    {BSP_INPUT_SCANCODE_COMMA, SDLK_COMMA},
    {BSP_INPUT_SCANCODE_DOT, SDLK_PERIOD},
    {BSP_INPUT_SCANCODE_SLASH, SDLK_SLASH},
    {BSP_INPUT_SCANCODE_RIGHTSHIFT, SDLK_RSHIFT},
    {BSP_INPUT_SCANCODE_KPASTERISK, SDLK_KP_MULTIPLY},
    {BSP_INPUT_SCANCODE_LEFTALT, SDLK_LALT},
    {BSP_INPUT_SCANCODE_CAPSLOCK, SDLK_CAPSLOCK},
    {BSP_INPUT_SCANCODE_F1, SDLK_F1},
    {BSP_INPUT_SCANCODE_F2, SDLK_F2},
    {BSP_INPUT_SCANCODE_F3, SDLK_F3},
    {BSP_INPUT_SCANCODE_F4, SDLK_F4},
    {BSP_INPUT_SCANCODE_F5, SDLK_F5},
    // F6 (the purple diamond) shows the frame rate: see handle_navigation()
    {BSP_INPUT_SCANCODE_F7, SDLK_F7},
    {BSP_INPUT_SCANCODE_F8, SDLK_F8},
    {BSP_INPUT_SCANCODE_F9, SDLK_F9},
    {BSP_INPUT_SCANCODE_F10, SDLK_F10},
    {BSP_INPUT_SCANCODE_NUMLOCK, SDLK_NUMLOCK},
    {BSP_INPUT_SCANCODE_SCROLLLOCK, SDLK_SCROLLOCK},
    {BSP_INPUT_SCANCODE_KP7, SDLK_KP7},
    {BSP_INPUT_SCANCODE_KP8, SDLK_KP8},
    {BSP_INPUT_SCANCODE_KP9, SDLK_KP9},
    {BSP_INPUT_SCANCODE_KPMINUS, SDLK_KP_MINUS},
    {BSP_INPUT_SCANCODE_KP4, SDLK_KP4},
    {BSP_INPUT_SCANCODE_KP5, SDLK_KP5},
    {BSP_INPUT_SCANCODE_KP6, SDLK_KP6},
    {BSP_INPUT_SCANCODE_KPPLUS, SDLK_KP_PLUS},
    {BSP_INPUT_SCANCODE_KP1, SDLK_KP1},
    {BSP_INPUT_SCANCODE_KP2, SDLK_KP2},
    {BSP_INPUT_SCANCODE_KP3, SDLK_KP3},
    {BSP_INPUT_SCANCODE_KP0, SDLK_KP0},
    {BSP_INPUT_SCANCODE_KPDOT, SDLK_KP_PERIOD},
    {BSP_INPUT_SCANCODE_F11, SDLK_F11},
    {BSP_INPUT_SCANCODE_F12, SDLK_F12},
    {BSP_INPUT_SCANCODE_ESCAPED_KPENTER, SDLK_KP_ENTER},
    {BSP_INPUT_SCANCODE_ESCAPED_RCTRL, SDLK_RCTRL},
    {BSP_INPUT_SCANCODE_ESCAPED_GREY_KPSLASH, SDLK_KP_DIVIDE},
    {BSP_INPUT_SCANCODE_ESCAPED_RALT, SDLK_RALT},
    {BSP_INPUT_SCANCODE_ESCAPED_GREY_HOME, SDLK_HOME},
    {BSP_INPUT_SCANCODE_ESCAPED_GREY_UP, SDLK_UP},
    {BSP_INPUT_SCANCODE_ESCAPED_GREY_PGUP, SDLK_PAGEUP},
    {BSP_INPUT_SCANCODE_ESCAPED_GREY_LEFT, SDLK_LEFT},
    {BSP_INPUT_SCANCODE_ESCAPED_GREY_RIGHT, SDLK_RIGHT},
    {BSP_INPUT_SCANCODE_ESCAPED_GREY_END, SDLK_END},
    {BSP_INPUT_SCANCODE_ESCAPED_GREY_DOWN, SDLK_DOWN},
    {BSP_INPUT_SCANCODE_ESCAPED_GREY_PGDN, SDLK_PAGEDOWN},
    {BSP_INPUT_SCANCODE_ESCAPED_GREY_INSERT, SDLK_INSERT},
    {BSP_INPUT_SCANCODE_ESCAPED_GREY_DEL, SDLK_DELETE},
};

static SDLKey to_sym(uint32_t pc)
{
    for (size_t i = 0; i < sizeof(scancode_map) / sizeof(scancode_map[0]); i++) {
        if (scancode_map[i].pc == pc) {
            return (SDLKey)scancode_map[i].sym;
        }
    }
    return SDLK_UNKNOWN;
}

// Event queue

#define QUEUE_SIZE 128
static SDL_Event queue[QUEUE_SIZE];
static int queue_head, queue_count;

static void push(const SDL_Event* ev)
{
    if (queue_count == QUEUE_SIZE) {
        return;
    }
    queue[(queue_head + queue_count) % QUEUE_SIZE] = *ev;
    queue_count++;
}

int SDL_PushEvent(SDL_Event* event)
{
    if (event == NULL) {
        return -1;
    }
    push(event);
    return 0;
}

// Keyboard state

static Uint8 key_state[SDLK_LAST];
static SDLMod mod_state;
static bool unicode_enabled;

static SDLMod mod_of(SDLKey sym)
{
    switch (sym) {
        case SDLK_LSHIFT: return KMOD_LSHIFT;
        case SDLK_RSHIFT: return KMOD_RSHIFT;
        case SDLK_LCTRL: return KMOD_LCTRL;
        case SDLK_RCTRL: return KMOD_RCTRL;
        case SDLK_LALT: return KMOD_LALT;
        case SDLK_RALT: return KMOD_RALT;
        default: return KMOD_NONE;
    }
}

// The character of a key on a US layout.
static Uint16 unicode_of(SDLKey sym)
{
    const bool shift = (mod_state & KMOD_SHIFT) != 0;
    if (sym >= SDLK_a && sym <= SDLK_z) {
        const bool upper = shift != ((mod_state & KMOD_CAPS) != 0);
        return upper ? (Uint16)(sym - SDLK_a + 'A') : (Uint16)sym;
    }
    if (sym == SDLK_RETURN || sym == SDLK_BACKSPACE || sym == SDLK_TAB || sym == SDLK_ESCAPE) {
        return (Uint16)sym;
    }
    if (sym >= 128) {
        return 0;
    }
    if (!shift) {
        return (Uint16)sym;
    }
    static const char unshifted[] = "1234567890-=[]\\;',./`";
    static const char shifted[] = "!@#$%^&*()_+{}|:\"<>?~";
    const char* p = strchr(unshifted, (int)sym);
    return (p != NULL && *p != '\0') ? (Uint16)shifted[p - unshifted] : (Uint16)sym;
}

// Key repeat, as SDL_EnableKeyRepeat() asks for.
static int repeat_delay_ms, repeat_interval_ms;
static SDLKey repeat_sym = SDLK_UNKNOWN;
static int64_t repeat_next_us;

static void push_key(SDLKey sym, bool pressed)
{
    if (sym == SDLK_UNKNOWN) {
        return;
    }
    const SDLMod mod = mod_of(sym);
    if (mod != KMOD_NONE) {
        mod_state = (SDLMod)(pressed ? (mod_state | mod) : (mod_state & ~mod));
    }
    if (sym == SDLK_CAPSLOCK && pressed) {
        mod_state = (SDLMod)(mod_state ^ KMOD_CAPS);
    }
    key_state[sym] = pressed ? SDL_PRESSED : SDL_RELEASED;

    SDL_Event ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = pressed ? SDL_KEYDOWN : SDL_KEYUP;
    ev.key.state = pressed ? SDL_PRESSED : SDL_RELEASED;
    ev.key.keysym.sym = sym;
    ev.key.keysym.mod = mod_state;
    if (pressed && unicode_enabled) {
        ev.key.keysym.unicode = unicode_of(sym);
    }
    push(&ev);

    if (pressed && mod == KMOD_NONE && repeat_delay_ms > 0) {
        repeat_sym = sym;
        repeat_next_us = esp_timer_get_time() + (int64_t)repeat_delay_ms * 1000;
    } else if (!pressed && sym == repeat_sym) {
        repeat_sym = SDLK_UNKNOWN;
    }
}

static void repeat_keys(void)
{
    if (repeat_sym == SDLK_UNKNOWN || repeat_interval_ms <= 0) {
        return;
    }
    const int64_t now = esp_timer_get_time();
    if (now < repeat_next_us) {
        return;
    }
    repeat_next_us = now + (int64_t)repeat_interval_ms * 1000;
    SDL_Event ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = SDL_KEYDOWN;
    ev.key.state = SDL_PRESSED;
    ev.key.keysym.sym = repeat_sym;
    ev.key.keysym.mod = mod_state;
    if (unicode_enabled) {
        ev.key.keysym.unicode = unicode_of(repeat_sym);
    }
    push(&ev);
}

int SDL_EnableKeyRepeat(int delay, int interval)
{
    repeat_delay_ms = delay;
    repeat_interval_ms = interval;
    if (delay == 0) {
        repeat_sym = SDLK_UNKNOWN;
    }
    return 0;
}

int SDL_EnableUNICODE(int enable)
{
    const int previous = unicode_enabled;
    if (enable >= 0) {
        unicode_enabled = enable != 0;
    }
    return previous;
}

Uint8* SDL_GetKeyState(int* numkeys)
{
    if (numkeys != NULL) {
        *numkeys = SDLK_LAST;
    }
    return key_state;
}

SDLMod SDL_GetModState(void)
{
    return mod_state;
}

// Mouse: none yet.

static int cursor_visible = SDL_ENABLE;

Uint8 SDL_GetMouseState(int* x, int* y)
{
    if (x != NULL) *x = 0;
    if (y != NULL) *y = 0;
    return 0;
}

Uint8 SDL_GetRelativeMouseState(int* x, int* y)
{
    return SDL_GetMouseState(x, y);
}

int SDL_ShowCursor(int toggle)
{
    if (toggle == SDL_ENABLE || toggle == SDL_DISABLE) {
        cursor_visible = toggle;
    }
    return cursor_visible;
}

// Badge input

static void handle_scancode(uint32_t code)
{
    const bool release = (code & BSP_INPUT_SCANCODE_RELEASE_MODIFIER) != 0;
    code &= ~(uint32_t)BSP_INPUT_SCANCODE_RELEASE_MODIFIER;
    if (code == BSP_INPUT_SCANCODE_SPACE) {
        return;  // the space keys come as navigation events
    }
    push_key(to_sym(code), !release);
}

static void handle_navigation(const bsp_input_event_args_navigation_t* nav)
{
    switch (nav->key) {
        case BSP_INPUT_NAVIGATION_KEY_F6:
            // The purple diamond: Descent uses F6 only in network games.
            if (nav->state) {
                dxx_tanmatsu_toggle_fps();
            }
            break;
        case BSP_INPUT_NAVIGATION_KEY_SPACE_L:
            push_key(SDLK_LCTRL, nav->state);
            break;
        case BSP_INPUT_NAVIGATION_KEY_SPACE_M:
            push_key(SDLK_SPACE, nav->state);
            break;
        case BSP_INPUT_NAVIGATION_KEY_SPACE_R:
            push_key(SDLK_LALT, nav->state);
            break;
        case BSP_INPUT_NAVIGATION_KEY_VOLUME_UP:
        case BSP_INPUT_NAVIGATION_KEY_VOLUME_DOWN:
            if (nav->state) {
                audio_set_volume(audio_get_volume() + (nav->key == BSP_INPUT_NAVIGATION_KEY_VOLUME_UP ? 5 : -5));
            }
            break;
        default:
            break;  // everything else also arrives as a scancode
    }
}

void SDL_PumpEvents(void)
{
    static QueueHandle_t input_queue;
    if (input_queue == NULL) {
        bsp_input_get_queue(&input_queue);
    }
    bsp_input_event_t event;
    while (input_queue != NULL && queue_count < QUEUE_SIZE - 4 && xQueueReceive(input_queue, &event, 0) == pdTRUE) {
        switch (event.type) {
            case INPUT_EVENT_TYPE_SCANCODE:
                handle_scancode(event.args_scancode.scancode);
                break;
            case INPUT_EVENT_TYPE_NAVIGATION:
                handle_navigation(&event.args_navigation);
                break;
            case INPUT_EVENT_TYPE_ACTION:
                if (event.args_action.type == BSP_INPUT_ACTION_TYPE_POWER_BUTTON && event.args_action.state) {
                    dxx_tanmatsu_quit();
                }
                break;
            default:
                break;
        }
    }
    repeat_keys();
}

int SDL_PeepEvents(SDL_Event* events, int numevents, SDL_eventaction action, Uint32 mask)
{
    int found = 0;
    if (action == SDL_ADDEVENT) {
        for (int i = 0; i < numevents; i++) {
            push(&events[i]);
        }
        return numevents;
    }
    SDL_Event kept[QUEUE_SIZE];
    int n_kept = 0;
    for (int i = 0; i < queue_count; i++) {
        SDL_Event* ev = &queue[(queue_head + i) % QUEUE_SIZE];
        const bool match = (SDL_EVENTMASK(ev->type) & mask) != 0 && found < numevents;
        if (match) {
            if (events != NULL) {
                events[found] = *ev;
            }
            found++;
        }
        if (!match || action == SDL_PEEKEVENT) {
            kept[n_kept++] = *ev;
        }
    }
    if (action == SDL_GETEVENT) {
        memcpy(queue, kept, n_kept * sizeof(SDL_Event));
        queue_head = 0;
        queue_count = n_kept;
    }
    return found;
}

int SDL_PollEvent(SDL_Event* event)
{
    SDL_PumpEvents();
    return SDL_PeepEvents(event, 1, event ? SDL_GETEVENT : SDL_PEEKEVENT, SDL_ALLEVENTS);
}
