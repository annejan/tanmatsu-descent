// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The message screens: text in an 8x16 font, doubled, written
// straight into a buffer in the panel's own direction. Only used before the
// engine owns the display. The engine does not clear the panel, so a message
// stays up until the game draws its first picture.

#include "bsp/display.h"
#include "esp_heap_caps.h"
#include "screen.h"
#include "unscii_16.h"

#include <stdbool.h>
#include <string.h>

#define SCALE   2
#define CHAR_W  (8 * SCALE)
#define LINE_H  (15 * SCALE)
#define MARGIN  48
#define COLUMNS 44

#define BLACK 0x0000
#define WHITE 0xFFFF
#define GREY  0xA514
#define TITLE 0xFD04

static uint16_t* buffer;
static size_t    panel_w, panel_h;
static int       width, height;  // as the player sees it

static void put(int x, int y, uint16_t colour) {
    if (x < 0 || y < 0 || x >= width || y >= height) {
        return;
    }
    size_t row, column;
    switch (bsp_display_get_default_rotation()) {
        case BSP_DISPLAY_ROTATION_90:
            row    = panel_h - 1 - x;
            column = y;
            break;
        case BSP_DISPLAY_ROTATION_180:
            row    = panel_h - 1 - y;
            column = panel_w - 1 - x;
            break;
        case BSP_DISPLAY_ROTATION_270:  // the Tanmatsu
            row    = x;
            column = panel_w - 1 - y;
            break;
        default:
            row    = y;
            column = x;
            break;
    }
    buffer[row * panel_w + column] = colour;
}

static void fill(int x0, int y0, int w, int h, uint16_t colour) {
    for (int y = y0; y < y0 + h; y++) {
        for (int x = x0; x < x0 + w; x++) {
            put(x, y, colour);
        }
    }
}

// One line of at most n characters. What the font lacks is a question mark.
static void text(int x, int y, const char* s, size_t n, uint16_t colour) {
    for (; n > 0 && *s != '\0'; n--, s++, x += CHAR_W) {
        const unsigned char c     = (unsigned char)*s;
        const uint8_t*      glyph = unscii_16[(c >= 32 && c < 127 ? c : '?') - 32];
        for (int row = 0; row < 16; row++) {
            for (int bit = 0; bit < 8; bit++) {
                if (glyph[row] & (0x80 >> bit)) {
                    fill(x + bit * SCALE, y + row * SCALE, SCALE, SCALE, colour);
                }
            }
        }
    }
}

// A text of more lines, broken at a space where a line is too long. Returns
// the place below the last line.
static int paragraph(int y, const char* s, uint16_t colour) {
    while (*s != '\0') {
        size_t       n    = strcspn(s, "\n");
        const char*  next = s + n + (s[n] == '\n' ? 1 : 0);
        if (n > COLUMNS) {
            n = COLUMNS;
            while (n > 0 && s[n] != ' ') {
                n--;
            }
            next = s + n + 1;
            if (n == 0) {  // one long word: a path
                n    = COLUMNS;
                next = s + n;
            }
        }
        text(MARGIN, y, s, n, colour);
        y += LINE_H;
        s  = next;
    }
    return y;
}

static bool begin(void) {
    bsp_display_color_format_t format = 0;
    bsp_display_endianness_t   endian = 0;
    if (bsp_display_get_parameters(&panel_w, &panel_h, &format, &endian) != ESP_OK ||
        format != BSP_DISPLAY_COLOR_FORMAT_16_565RGB) {
        return false;
    }
    const bsp_display_rotation_t turn = bsp_display_get_default_rotation();
    const bool sideways = turn == BSP_DISPLAY_ROTATION_90 || turn == BSP_DISPLAY_ROTATION_270;
    width               = (int)(sideways ? panel_h : panel_w);
    height              = (int)(sideways ? panel_w : panel_h);
    buffer = heap_caps_aligned_alloc(128, panel_w * panel_h * sizeof(uint16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (buffer == NULL) {
        return false;
    }
    memset(buffer, 0, panel_w * panel_h * sizeof(uint16_t));
    paragraph(32, "Descent", TITLE);
    return true;
}

void screen_show(const char* message, const char* footer) {
    if (!begin()) {
        return;
    }
    paragraph(32 + 2 * LINE_H, message, WHITE);
    text(MARGIN, height - 32 - LINE_H, footer, COLUMNS, GREY);
    bsp_display_blit(0, 0, panel_w, panel_h, buffer);
    // No answer: the panel may still read the picture, so it stays.
    if (bsp_display_wait(1000) == ESP_OK) {
        heap_caps_free(buffer);
    }
    buffer = NULL;
}
