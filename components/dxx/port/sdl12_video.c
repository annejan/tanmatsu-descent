// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// SDL 1.2 video for DXX-Rebirth's software renderer (similar/arch/sdl/gr.cpp).
//
// The game draws into an 8-bit "canvas" surface with a palette. Each frame it
// blits the canvas to the screen surface and flips. Here the screen surface
// is an RGB565 picture for display.c: the blit turns palette indices into
// RGB565, and the flip hands the picture to the PPA task, which scales and
// rotates it onto the panel while the game draws the next frame into the
// other of two pictures.
//
// The PPA's blending engine does the conversion: it reads the canvas as L8
// through the palette (components/esp_driver_ppa adds that) and writes the
// RGB565 picture by DMA. Without the PPA the CPU converts, on core 0. (On
// core 1 it was no faster: the canvas and the pictures are in PSRAM, and
// the game slowed down by as much as the conversion took off it, because
// both cores share the PSRAM bandwidth.)

#include <SDL.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "autorun.h"
#include "display.h"
#include "esp_cache.h"
#include "driver/ppa.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "sdl12_tanmatsu.h"

static char const TAG[] = "sdl-video";

#ifndef DXX_RELEASE
static int64_t stat_convert_us;  // 8-bit to RGB565 into the screen (SDL_UpperBlit)
static int64_t stat_present_us;  // in display_present_async()
#endif

// The panel is 800x480. Smaller modes are scaled up by the PPA.
#define MAX_W 800
#define MAX_H 480

// Kept with each surface: the palette as RGB565, and as ARGB8888 for the PPA.
struct private_hwdata {
    Uint16 lut[256];
    Uint32 clut[256];
};

static ppa_client_handle_t blend_client;  // NULL: the CPU converts

static SDL_Surface* screen;
static Uint16* pictures[2];  // the screen surface's pixels alternate between these
static int back;              // index of the picture being drawn
static bool display_ready;

static void convert(Uint16* out, const Uint8* in, const Uint16* lut, int n)
{
    // Four pixels at a time: one 32-bit read and two 32-bit writes instead
    // of four of each. Both buffers are in PSRAM, so the number of accesses
    // is what costs.
    int i = 0;
    if ((((uintptr_t)in | (uintptr_t)out) & 3) == 0) {
        for (; i + 4 <= n; i += 4) {
            const uint32_t p = *(const uint32_t*)(in + i);
            uint32_t* q = (uint32_t*)(out + i);
            q[0] = lut[p & 0xFF] | ((uint32_t)lut[(p >> 8) & 0xFF] << 16);
            q[1] = lut[(p >> 16) & 0xFF] | ((uint32_t)lut[p >> 24] << 16);
        }
    }
    for (; i < n; i++) {
        out[i] = lut[in[i]];
    }
}


void sdl12_video_size(int* w, int* h)
{
    *w = screen ? screen->w : 320;
    *h = screen ? screen->h : 200;
}

static SDL_Surface* new_surface(Uint32 flags, int w, int h, int depth, void* pixels)
{
    SDL_Surface* s = (SDL_Surface*)calloc(1, sizeof(SDL_Surface));
    SDL_PixelFormat* f = (SDL_PixelFormat*)calloc(1, sizeof(SDL_PixelFormat));
    if (s == NULL || f == NULL) {
        free(s);
        free(f);
        SDL_SetError("Out of memory");
        return NULL;
    }
    s->flags = flags;
    s->format = f;
    s->w = w;
    s->h = h;
    s->clip_rect.w = w;
    s->clip_rect.h = h;
    s->refcount = 1;
    f->BitsPerPixel = depth;
    f->BytesPerPixel = depth / 8;
    f->alpha = 255;
    s->pitch = w * f->BytesPerPixel;

    if (depth == 8) {
        SDL_Palette* p = (SDL_Palette*)calloc(1, sizeof(SDL_Palette));
        SDL_Color* colors = (SDL_Color*)calloc(256, sizeof(SDL_Color));
        s->hwdata = (struct private_hwdata*)calloc(1, sizeof(struct private_hwdata));
        if (p == NULL || colors == NULL || s->hwdata == NULL) {
            free(p);
            free(colors);
            SDL_FreeSurface(s);
            SDL_SetError("Out of memory");
            return NULL;
        }
        p->ncolors = 256;
        p->colors = colors;
        f->palette = p;
    } else {
        f->Rmask = 0xF800;
        f->Gmask = 0x07E0;
        f->Bmask = 0x001F;
        f->Rshift = 11;
        f->Gshift = 5;
        f->Rloss = 3;
        f->Gloss = 2;
        f->Bloss = 3;
        f->Aloss = 8;
    }

    if (pixels != NULL) {
        s->pixels = pixels;
        s->flags |= SDL_PREALLOC;
    } else {
        s->pixels = heap_caps_calloc(1, (size_t)s->pitch * h, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (s->pixels == NULL) {
            SDL_FreeSurface(s);
            SDL_SetError("Out of memory");
            return NULL;
        }
    }
    return s;
}

SDL_Surface* SDL_CreateRGBSurface(Uint32 flags, int width, int height, int depth, Uint32 Rmask, Uint32 Gmask,
                                  Uint32 Bmask, Uint32 Amask)
{
    (void)Rmask;
    (void)Gmask;
    (void)Bmask;
    (void)Amask;
    if (depth != 8 && depth != 16) {
        SDL_SetError("Only 8 and 16 bit surfaces");
        return NULL;
    }
    return new_surface(flags & ~SDL_PREALLOC, width, height, depth, NULL);
}

void SDL_FreeSurface(SDL_Surface* s)
{
    if (s == NULL || s == screen) {
        return;
    }
    if (--s->refcount > 0) {
        return;
    }
    if (!(s->flags & SDL_PREALLOC)) {
        heap_caps_free(s->pixels);
    }
    if (s->format != NULL) {
        if (s->format->palette != NULL) {
            free(s->format->palette->colors);
            free(s->format->palette);
        }
        free(s->format);
    }
    free(s->hwdata);
    free(s);
}

int SDL_SetColors(SDL_Surface* s, SDL_Color* colors, int first, int ncolors)
{
    if (s == NULL || s->format->palette == NULL) {
        return 0;
    }
    SDL_Palette* p = s->format->palette;
    for (int i = 0; i < ncolors && first + i < p->ncolors; i++) {
        const SDL_Color c = colors[i];
        p->colors[first + i] = c;
        s->hwdata->lut[first + i] = (Uint16)(((c.r >> 3) << 11) | ((c.g >> 2) << 5) | (c.b >> 3));
        s->hwdata->clut[first + i] = 0xFF000000u | ((Uint32)c.r << 16) | ((Uint32)c.g << 8) | c.b;
    }
    return 1;
}

int SDL_SetPalette(SDL_Surface* s, int flags, SDL_Color* colors, int first, int ncolors)
{
    (void)flags;
    return SDL_SetColors(s, colors, first, ncolors);
}

Uint32 SDL_MapRGB(const SDL_PixelFormat* const format, const Uint8 r, const Uint8 g, const Uint8 b)
{
    if (format->palette == NULL) {
        return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
    }
    // The nearest palette entry.
    const SDL_Palette* p = format->palette;
    Uint32 best = 0;
    int best_d = 0x7FFFFFFF;
    for (int i = 0; i < p->ncolors; i++) {
        int dr = p->colors[i].r - r;
        int dg = p->colors[i].g - g;
        int db = p->colors[i].b - b;
        int d = dr * dr + dg * dg + db * db;
        if (d < best_d) {
            best_d = d;
            best = i;
            if (d == 0) {
                break;
            }
        }
    }
    return best;
}

Uint32 SDL_MapRGBA(const SDL_PixelFormat* const format, const Uint8 r, const Uint8 g, const Uint8 b, const Uint8 a)
{
    (void)a;
    return SDL_MapRGB(format, r, g, b);
}

// Clips `rect` (or the whole surface for NULL) to the surface.
static bool clip(const SDL_Surface* s, const SDL_Rect* rect, int* x, int* y, int* w, int* h)
{
    int x0 = rect ? rect->x : 0;
    int y0 = rect ? rect->y : 0;
    int x1 = rect ? x0 + rect->w : s->w;
    int y1 = rect ? y0 + rect->h : s->h;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > s->w) x1 = s->w;
    if (y1 > s->h) y1 = s->h;
    *x = x0;
    *y = y0;
    *w = x1 - x0;
    *h = y1 - y0;
    return *w > 0 && *h > 0;
}

int SDL_FillRect(SDL_Surface* dst, SDL_Rect* dstrect, Uint32 color)
{
    int x, y, w, h;
    if (dst == NULL || !clip(dst, dstrect, &x, &y, &w, &h)) {
        return 0;
    }

    for (int row = y; row < y + h; row++) {
        Uint8* line = (Uint8*)dst->pixels + row * dst->pitch;
        if (dst->format->BytesPerPixel == 1) {
            memset(line + x, (int)color, w);
        } else {
            Uint16* p = (Uint16*)line + x;
            for (int i = 0; i < w; i++) {
                p[i] = (Uint16)color;
            }
        }
    }
    return 0;
}

int SDL_UpperBlit(SDL_Surface* src, SDL_Rect* srcrect, SDL_Surface* dst, SDL_Rect* dstrect)
{
    if (src == NULL || dst == NULL) {
        SDL_SetError("Blit with no surface");
        return -1;
    }
    int sx, sy, w, h;
    if (!clip(src, srcrect, &sx, &sy, &w, &h)) {
        return 0;
    }
    int dx = dstrect ? dstrect->x : 0;
    int dy = dstrect ? dstrect->y : 0;
    if (dx < 0) { sx -= dx; w += dx; dx = 0; }
    if (dy < 0) { sy -= dy; h += dy; dy = 0; }
    if (dx + w > dst->w) w = dst->w - dx;
    if (dy + h > dst->h) h = dst->h - dy;
    if (w <= 0 || h <= 0) {
        return 0;
    }

    const int sbpp = src->format->BytesPerPixel;
    const int dbpp = dst->format->BytesPerPixel;
#ifndef DXX_RELEASE
    const int64_t t0 = esp_timer_get_time();
#endif

    // The whole canvas to the screen, as gr_flip() does each frame: by the
    // PPA. The blend takes the canvas as both background and foreground,
    // with the foreground opaque, so the output is the canvas in RGB565.
    if (blend_client != NULL && dst == screen && sbpp == 1 && sx == 0 && sy == 0 && dx == 0 && dy == 0 &&
        w == dst->w && h == dst->h && src->pitch == w) {
        const ppa_in_pic_blk_config_t in = {
            .buffer   = src->pixels,
            .pic_w    = (uint32_t)w,
            .pic_h    = (uint32_t)h,
            .block_w  = (uint32_t)w,
            .block_h  = (uint32_t)h,
            .blend_cm = PPA_BLEND_COLOR_MODE_A8,  // read as L8 through the table
        };
        const ppa_blend_oper_config_t op = {
            .in_bg = in,
            .in_fg = in,
            .out =
                {
                    .buffer      = dst->pixels,
                    .buffer_size = ((size_t)w * h * 2 + 63) & ~(size_t)63,  // display_alloc_buffer()
                    .pic_w       = (uint32_t)w,
                    .pic_h       = (uint32_t)h,
                    .blend_cm    = PPA_BLEND_COLOR_MODE_RGB565,
                },
            .bg_alpha_update_mode = PPA_ALPHA_FIX_VALUE,
            .bg_alpha_fix_val     = 255,
            .fg_alpha_update_mode = PPA_ALPHA_FIX_VALUE,
            .fg_alpha_fix_val     = 255,
            .mode                 = PPA_TRANS_MODE_BLOCKING,
        };
        ppa_blend_set_l8_clut(src->hwdata->clut);
        const esp_err_t res = ppa_do_blend(blend_client, &op);
        ppa_blend_set_l8_clut(NULL);
        if (res == ESP_OK) {
#ifndef DXX_RELEASE
            stat_convert_us += esp_timer_get_time() - t0;
#endif
            return 0;
        }
        ESP_LOGW(TAG, "PPA blend failed (%s), converting with the CPU", esp_err_to_name(res));
        ppa_unregister_client(blend_client);
        blend_client = NULL;
    }

    for (int row = 0; row < h; row++) {
        const Uint8* in = (const Uint8*)src->pixels + (sy + row) * src->pitch + sx * sbpp;
        Uint8* out = (Uint8*)dst->pixels + (dy + row) * dst->pitch + dx * dbpp;
        if (sbpp == dbpp) {
            memcpy(out, in, (size_t)w * sbpp);
        } else if (sbpp == 1 && dbpp == 2) {
            convert((Uint16*)out, in, src->hwdata->lut, w);
        } else {
            SDL_SetError("Unsupported blit");
            return -1;
        }
    }
#ifndef DXX_RELEASE
    if (dst == screen) {
        stat_convert_us += esp_timer_get_time() - t0;
    }
#endif
    return 0;
}

// The mouse cursor: SDL 1.2 draws the system's; here it goes into the picture
// after the conversion, just before it is handed over. "X" outline, "." fill.
static const char* const cursor_shape[] = {
    "X",
    "XX",
    "X.X",
    "X..X",
    "X...X",
    "X....X",
    "X.....X",
    "X......X",
    "X.......X",
    "X........X",
    "X.....XXXXX",
    "X..X..X",
    "X.X X..X",
    "XX  X..X",
    "X    X..X",
    "     X..X",
    "      XX",
};

static void draw_cursor(Uint16* picture, int w, int h)
{
    int cx, cy;
    if (!sdl12_mouse_cursor(&cx, &cy)) {
        return;
    }
    for (int row = 0; row < (int)(sizeof(cursor_shape) / sizeof(cursor_shape[0])); row++) {
        const int y = cy + row;
        if (y < 0 || y >= h) {
            continue;
        }
        for (int col = 0; cursor_shape[row][col] != '\0'; col++) {
            const int x = cx + col;
            const char c = cursor_shape[row][col];
            if (x < 0 || x >= w || c == ' ') {
                continue;
            }
            picture[y * w + x] = c == 'X' ? 0x0000 : 0xFFFF;
        }
    }
}

int SDL_Flip(SDL_Surface* s)
{
    if (s != screen || !display_ready) {
        return 0;
    }
    // display_present_async() returns once the previous picture is on the
    // panel, so the other picture is free to draw into.
#ifndef DXX_RELEASE
    const int64_t t0 = esp_timer_get_time();
#endif
    draw_cursor(pictures[back], screen->w, screen->h);
    display_present_async(pictures[back]);
#ifdef DXX_AUTORUN
    autorun_frame();
#endif
    back ^= 1;
    screen->pixels = pictures[back];
#ifndef DXX_RELEASE
    // The frame rate in the log every 5 s (F6 shows the game's own counter),
    // and where a frame's time goes.
    static int64_t fps_start;
    static int     fps_frames;
    const int64_t  now = esp_timer_get_time();
    stat_present_us += now - t0;
    fps_frames++;
    if (fps_start == 0) {
        fps_start       = now;
        stat_convert_us = 0;
        stat_present_us = 0;
    } else if (now - fps_start >= 5000000) {
        const double frame_ms   = (now - fps_start) / 1000.0 / fps_frames;
        const double convert_ms = stat_convert_us / 1000.0 / fps_frames;
        const double present_ms = stat_present_us / 1000.0 / fps_frames;
        ESP_LOGI(TAG, "%.1f fps at %dx%d: %.1f ms a frame, %.1f game, %.1f colour conversion, %.1f waiting for the panel",
                 1000.0 / frame_ms, screen->w, screen->h, frame_ms, frame_ms - convert_ms - present_ms, convert_ms,
                 present_ms);
        fps_start       = now;
        fps_frames      = 0;
        stat_convert_us = 0;
        stat_present_us = 0;
    }
#endif
    return 0;
}

#if !defined(DXX_RELEASE) || defined(DXX_AUTORUN)
// For unattended runs (autorun.c): the picture that is on the panel, before
// the PPA scales and turns it, as a text line "width height" and then the
// RGB565 pixels. Call from the game task.
void sdl12_video_dump(const char* path)
{
    if (!display_ready || screen == NULL) {
        return;
    }
    display_present_wait();
    const Uint16* shown = pictures[back ^ 1];
    const size_t  bytes = (size_t)screen->w * screen->h * 2;
    // The PPA wrote these pixels: the CPU's cache may hold older ones.
    esp_cache_msync((void*)shown, (bytes + 63) & ~(size_t)63, ESP_CACHE_MSYNC_FLAG_DIR_M2C);
    FILE* f = fopen(path, "wb");
    if (f == NULL) {
        ESP_LOGW(TAG, "Cannot write %s", path);
        return;
    }
    fprintf(f, "%d %d\n", screen->w, screen->h);
    const size_t done = fwrite(shown, 1, bytes, f);
    fclose(f);
    ESP_LOGI(TAG, "Wrote %s: %dx%d, %u bytes", path, screen->w, screen->h, (unsigned)done);
}
#endif

void SDL_UpdateRect(SDL_Surface* s, Sint32 x, Sint32 y, Uint32 w, Uint32 h)
{
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    SDL_Flip(s);
}

void SDL_UpdateRects(SDL_Surface* s, int numrects, SDL_Rect* rects)
{
    (void)numrects;
    (void)rects;
    SDL_Flip(s);
}

int SDL_VideoModeOK(int width, int height, int bpp, Uint32 flags)
{
    (void)bpp;
    (void)flags;
    return (width >= 320 && height >= 200 && width <= MAX_W && height <= MAX_H) ? 16 : 0;
}

SDL_Rect** SDL_ListModes(SDL_PixelFormat* format, Uint32 flags)
{
    (void)format;
    (void)flags;
    static SDL_Rect modes[] = {
        {0, 0, 800, 480}, {0, 0, 640, 480}, {0, 0, 640, 400}, {0, 0, 400, 240}, {0, 0, 320, 240}, {0, 0, 320, 200},
    };
    static SDL_Rect* list[] = {&modes[0], &modes[1], &modes[2], &modes[3], &modes[4], &modes[5], NULL};
    return list;
}

SDL_Surface* SDL_SetVideoMode(int width, int height, int bpp, Uint32 flags)
{
    (void)bpp;
    if (!SDL_VideoModeOK(width, height, 16, flags)) {
        SDL_SetError("Mode %dx%d is not supported", width, height);
        return NULL;
    }

    if (display_ready) {
        display_present_wait();
    }
    for (int i = 0; i < 2; i++) {
        heap_caps_free(pictures[i]);
        pictures[i] = display_alloc_buffer(width, height);
        if (pictures[i] == NULL) {
            SDL_SetError("Out of memory for a %dx%d picture", width, height);
            return NULL;
        }
    }
    esp_err_t res = display_ready ? display_set_picture_size(width, height) : display_init(width, height);
    if (res != ESP_OK) {
        SDL_SetError("Display set-up failed: %s", esp_err_to_name(res));
        return NULL;
    }
    display_ready = true;
    back = 0;

    if (blend_client == NULL) {
        const ppa_client_config_t config = {
            .oper_type             = PPA_OPERATION_BLEND,
            .max_pending_trans_num = 1,
        };
        if (ppa_register_client(&config, &blend_client) != ESP_OK) {
            ESP_LOGW(TAG, "No PPA blend client, converting with the CPU");
            blend_client = NULL;
        }
    }

    if (screen == NULL) {
        screen = new_surface(SDL_SWSURFACE | SDL_PREALLOC, width, height, 16, pictures[0]);
        if (screen == NULL) {
            return NULL;
        }
    } else {
        screen->w = width;
        screen->h = height;
        screen->pitch = width * 2;
        screen->clip_rect.w = width;
        screen->clip_rect.h = height;
        screen->pixels = pictures[0];
    }
    screen->flags |= flags & SDL_FULLSCREEN;
    ESP_LOGI(TAG, "Video mode %dx%d", width, height);
    return screen;
}

SDL_Surface* SDL_GetVideoSurface(void)
{
    return screen;
}

const SDL_VideoInfo* SDL_GetVideoInfo(void)
{
    static SDL_PixelFormat format = {
        NULL, 16, 2, 3, 2, 3, 8, 11, 5, 0, 0, 0xF800, 0x07E0, 0x001F, 0, 0, 255,
    };
    static SDL_VideoInfo info;
    info.vfmt = &format;
    info.current_w = screen ? screen->w : MAX_W;
    info.current_h = screen ? screen->h : MAX_H;
    return &info;
}

char* SDL_VideoDriverName(char* namebuf, int maxlen)
{
    if (namebuf != NULL && maxlen > 0) {
        strncpy(namebuf, "tanmatsu", maxlen - 1);
        namebuf[maxlen - 1] = '\0';
    }
    return namebuf;
}

// Window manager: there is no window.

void SDL_WM_SetCaption(const char* title, const char* icon)
{
    (void)title;
    (void)icon;
}

void SDL_WM_SetIcon(SDL_Surface* icon, Uint8* mask)
{
    (void)mask;
    SDL_FreeSurface(icon);
}

int SDL_WM_ToggleFullScreen(SDL_Surface* surface)
{
    if (surface != NULL) {
        surface->flags ^= SDL_FULLSCREEN;
    }
    return 1;
}

SDL_GrabMode SDL_WM_GrabInput(SDL_GrabMode mode)
{
    static SDL_GrabMode grab = SDL_GRAB_OFF;
    if (mode != SDL_GRAB_QUERY) {
        grab = mode;
    }
    return grab;
}

// Only used for the window icon.
SDL_Surface* SDL_LoadBMP_RW(SDL_RWops* src, int freesrc)
{
    if (src != NULL && freesrc) {
        SDL_RWclose(src);
    }
    SDL_SetError("No BMP support");
    return NULL;
}
