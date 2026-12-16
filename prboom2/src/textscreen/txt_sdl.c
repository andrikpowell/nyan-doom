//
// Copyright(C) 2005-2014 Simon Howard
//
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
//
// Text mode emulation in SDL
//

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "doomkeys.h"

#include "txt_main.h"
#include "txt_sdl.h"
#include "txt_utf8.h"
#include "lprintf.h"

#if defined(_MSC_VER) && !defined(__cplusplus)
#define inline __inline
#endif

// Direct functions to GL functions
static int is_opengl = false;
static int endoom_integer_scaling = false;

#define FONT_CHAR_W normal_font.w
#define FONT_CHAR_H normal_font.h
#define FONT_WIDTH 128
#define FONT_HEIGHT 288
#define SCREEN_COLS 80
#define SCREEN_ROWS 25
#define HEADER_ROWS 2

static GLuint gl_texture = 0;
static GLubyte *gl_texture_data;
static int glwindow_w = 0;
static int glwindow_h = 0;

// Fonts:
#include "fonts/normal.h"

// Time between character blinks in ms
#define BLINK_PERIOD 250

static SDL_Window *TXT_SDLWindow = NULL;
static SDL_Palette *palette;
static unsigned char *screendata;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static const char *header_title;

// Current input mode.
static txt_input_mode_t input_mode = TXT_INPUT_NORMAL;

// Dimensions of the screen image in screen coordinates (not pixels); this
// is the value that was passed to SDL_CreateWindow().
static int screen_image_w, screen_image_h;

static TxtSDLEventCallbackFunc event_callback;
static void *event_callback_data;

// Font we are using:
static const txt_font_t *font;

// Mapping from SDL keyboard scancode to internal key code.
static const int scancode_translate_table[] = SCANCODE_TO_KEYS_ARRAY;

static const SDL_Color ega_colors[] =
{
    {0x00, 0x00, 0x00, 0xff},          // 0: Black
    {0x00, 0x00, 0xa8, 0xff},          // 1: Blue
    {0x00, 0xa8, 0x00, 0xff},          // 2: Green
    {0x00, 0xa8, 0xa8, 0xff},          // 3: Cyan
    {0xa8, 0x00, 0x00, 0xff},          // 4: Red
    {0xa8, 0x00, 0xa8, 0xff},          // 5: Magenta
    {0xa8, 0x54, 0x00, 0xff},          // 6: Brown
    {0xa8, 0xa8, 0xa8, 0xff},          // 7: Grey
    {0x54, 0x54, 0x54, 0xff},          // 8: Dark grey
    {0x54, 0x54, 0xfe, 0xff},          // 9: Bright blue
    {0x54, 0xfe, 0x54, 0xff},          // 10: Bright green
    {0x54, 0xfe, 0xfe, 0xff},          // 11: Bright cyan
    {0xfe, 0x54, 0x54, 0xff},          // 12: Bright red
    {0xfe, 0x54, 0xfe, 0xff},          // 13: Bright magenta
    {0xfe, 0xfe, 0x54, 0xff},          // 14: Yellow
    {0xfe, 0xfe, 0xfe, 0xff},          // 15: Bright white
};

static int HeaderHeight(void)
{
    return header_title && *header_title ? HEADER_ROWS * FONT_CHAR_H : 0;
}

void TXT_SetHeader(const char *title)
{
    header_title = title;
}

void TXT_SetColor(txt_color_t color, int r, int g, int b)
{
    SDL_Color c = {r, g, b, 0xff};
    SDL_SetPaletteColors(palette, &c, color, 1);
}

//
// Initialize text mode screen
//
// Returns 1 if successful, 0 if an error occurred
//

void TXT_PreInit(SDL_Window *preset_window, SDL_Renderer *preset_renderer, int integer_scaling, int opengl)
{
    is_opengl = opengl;
    endoom_integer_scaling = integer_scaling;

    if (preset_window != NULL)
    {
        TXT_SDLWindow = preset_window;
    }

    // OpenGL doesn't use renderer
    if (opengl)
    {
        return;
    }

    if (preset_renderer != NULL)
    {
        renderer = preset_renderer;
    }
}

static int UseIntegerScaling(int w, int h)
{
    if (!endoom_integer_scaling)
        return 0;

    // Window aspect ratio less than txt aspect ratio?
    if (w * screen_image_h < h * screen_image_w)
    {
        // Window width is the constraint.
        const int border_w = w % screen_image_w;

        if (border_w >= 0 && border_w <= w / 6)
        {
            // Borders are small enough, so use integer scaling.
            return 1;
        }
    }
    else
    {
        // Window height is the constraint.
        const int border_h = h % screen_image_h;

        if (border_h >= 0 && border_h <= h / 6)
        {
            // Borders are small enough, so use integer scaling.
            return 1;
        }
    }

    return 0;
}

static void UpdateLogicalPresentation(void)
{
    SDL_RendererLogicalPresentation mode = SDL_LOGICAL_PRESENTATION_LETTERBOX;
    int w, h;

    SDL_GetWindowSizeInPixels(TXT_SDLWindow, &w, &h);

    if (UseIntegerScaling(w, h))
        mode = SDL_LOGICAL_PRESENTATION_INTEGER_SCALE;

    // Set width and height of the logical viewport for automatic scaling.
    SDL_SetRenderLogicalPresentation(renderer, screen_image_w, screen_image_h, mode);
}

int TXT_Init(void)
{
    SDL_WindowFlags flags = 0;

    if (!SDL_Init(SDL_INIT_VIDEO))
        return 0;

    if (is_opengl)
        return GL_TXT_Init();

    font = &normal_font;

    screen_image_w = TXT_SCREEN_W * font->w;
    screen_image_h = TXT_SCREEN_H * font->h + HeaderHeight();

    // try to initialize high dpi rendering.
    flags |= SDL_WINDOW_HIGH_PIXEL_DENSITY;

    if (TXT_SDLWindow == NULL)
    {
        TXT_SDLWindow = SDL_CreateWindow(NULL, screen_image_w, screen_image_h, flags);
        SDL_SetWindowMinimumSize(TXT_SDLWindow, screen_image_w, screen_image_h);
    }

    if (TXT_SDLWindow == NULL)
    {
        return 0;
    }

    if (renderer == NULL)
    {
        renderer = SDL_CreateRenderer(TXT_SDLWindow, NULL);
        SDL_SetRenderVSync(renderer, 1);
    }

    if (renderer == NULL)
    {
        return 0;
    }

    UpdateLogicalPresentation();

    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_INDEX8,
                                SDL_TEXTUREACCESS_STREAMING, screen_image_w,
                                screen_image_h);

    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_PIXELART);

    palette = SDL_CreatePalette(256);
    SDL_SetPaletteColors(palette, ega_colors, 0, 16);
    SDL_SetTexturePalette(texture, palette);

    screendata = malloc(TXT_SCREEN_W * TXT_SCREEN_H * 2);
    memset(screendata, 0, TXT_SCREEN_W * TXT_SCREEN_H * 2);

    return 1;
}

void TXT_Shutdown(void)
{
    if (is_opengl)
    {
        if (gl_texture != 0)
        {
            glDeleteTextures(1, &gl_texture);
            gl_texture = 0;
        }

        free(gl_texture_data);
        gl_texture_data = NULL;
    }

    free(screendata);
    screendata = NULL;
    SDL_DestroyTexture(texture);
    SDL_DestroyPalette(palette);
    texture = NULL;
    palette = NULL;
    header_title = NULL;
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

unsigned char *TXT_GetScreenData(void)
{
    return screendata;
}

static void DrawHeader(unsigned char *pixels, int pitch)
{
    int length, start_x;
    int x, y;

    if (!HeaderHeight())
        return;

    memset(pixels, TXT_COLOR_HEADER_BACKGROUND, HeaderHeight() * pitch);
    length = (int)strlen(header_title);
    if (length > TXT_SCREEN_W)
        length = TXT_SCREEN_W;
    start_x = (TXT_SCREEN_W - length) / 2;

    for (x = 0; x < length; ++x)
    {
        const unsigned char *glyph = font->data + (unsigned char)header_title[x] * font->h;

        for (y = 0; y < (int)font->h; ++y)
        {
            int column;
            unsigned char *destination = pixels + (HeaderHeight() - font->h) / 2 * pitch + y * pitch + (start_x + x) * font->w;

            for (column = 0; column < (int)font->w; ++column)
                destination[column] = glyph[y] & (1 << column) ? TXT_COLOR_HEADER_FOREGROUND : TXT_COLOR_HEADER_BACKGROUND;
        }
    }
}

static inline void UpdateCharacter(unsigned char *pixels, int pitch, int x, int y)
{
    unsigned char character;
    const uint8_t *p;
    unsigned char *s, *s1;
    unsigned int bit;
    int bg, fg;
    unsigned int x1, y1;

    p = &screendata[(y * TXT_SCREEN_W + x) * 2];
    character = p[0];

    fg = p[1] & 0xf;
    bg = (p[1] >> 4) & 0xf;

    if (bg & 0x8)
    {
        // blinking

        bg &= ~0x8;

        if (((SDL_GetTicks() / BLINK_PERIOD) % 2) == 0)
        {
            fg = bg;
        }
    }

    // How many bytes per line?
    p = &font->data[(character * font->w * font->h) / 8];
    bit = 0;

    s = pixels + (y * font->h + HeaderHeight()) * pitch + (x * font->w);

    for (y1=0; y1<font->h; ++y1)
    {
        s1 = s;

        for (x1=0; x1<font->w; ++x1)
        {
            if (*p & (1 << bit))
            {
                *s1++ = fg;
            }
            else
            {
                *s1++ = bg;
            }

            ++bit;
            if (bit == 8)
            {
                ++p;
                bit = 0;
            }
        }

        s += pitch;
    }
}

static int LimitToRange(int val, int min, int max)
{
    if (val < min)
    {
        return min;
    }
    else if (val > max)
    {
        return max;
    }
    else
    {
        return val;
    }
}

void TXT_UpdateScreenArea(int x, int y, int w, int h)
{
    void *pixels;
    int x_end, y_end;
    int pitch;
    SDL_LockTexture(texture, NULL, &pixels, &pitch);

    x_end = LimitToRange(x + w, 0, TXT_SCREEN_W);
    y_end = LimitToRange(y + h, 0, TXT_SCREEN_H);

    DrawHeader(pixels, pitch);

    x = LimitToRange(x, 0, TXT_SCREEN_W);
    y = LimitToRange(y, 0, TXT_SCREEN_H);

    for (int y1 = y; y1 < y_end; ++y1)
    {
        for (int x1 = x; x1 < x_end; ++x1)
        {
            UpdateCharacter(pixels, pitch, x1, y1);
        }
    }

    SDL_UnlockTexture(texture);

    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, texture, NULL, NULL);
    SDL_RenderPresent(renderer);
}

void TXT_UpdateScreen(void)
{
    if (is_opengl)
    {
        GL_TXT_UpdateScreen();
        return;
    }

    TXT_UpdateScreenArea(0, 0, TXT_SCREEN_W, TXT_SCREEN_H);
}

//
// OpenGL stuff
//

static void GL_TXT_SetupOrtho(int w, int h)
{
    const int logical_width = screen_image_w;
    const int logical_height = screen_image_h;
    float scale, scale_x, scale_y;
    float scaled_width, scaled_height;
    float offset_x, offset_y;

    scale_x = (float)w / logical_width;
    scale_y = (float)h / logical_height;
    scale = (scale_x < scale_y) ? scale_x : scale_y;

    if (UseIntegerScaling(w, h))
        scale = (float)(int)scale;

    // Calculate the scaled width and height
    scaled_width = logical_width * scale;
    scaled_height = logical_height * scale;

    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, w, h, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // offsets to center the image
    offset_x = (w - scaled_width) / 2.0f;
    offset_y = (h - scaled_height) / 2.0f;

    // Apply translation and scaling
    glTranslatef(offset_x, offset_y, 0.0f);
    glScalef(scale, scale, 1.0f);
}

int GL_TXT_Init(void)
{
    font = &normal_font;

    screen_image_w = TXT_SCREEN_W * font->w;
    screen_image_h = TXT_SCREEN_H * font->h + HeaderHeight();

    palette = SDL_CreatePalette(256);
    if (!palette)
        return 0;

    SDL_SetPaletteColors(palette, ega_colors, 0, 16);

    screendata = malloc(TXT_SCREEN_W * TXT_SCREEN_H * 2);
    memset(screendata, 0, TXT_SCREEN_W * TXT_SCREEN_H * 2);

    if (!TXT_SDLWindow)
        return 0;

    SDL_GetWindowSizeInPixels(TXT_SDLWindow, &glwindow_w, &glwindow_h);

    GL_TXT_SetupOrtho(glwindow_w, glwindow_h);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, FONT_WIDTH, FONT_HEIGHT, 0, GL_RED, GL_UNSIGNED_BYTE, font->data);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    return 1;
}

static void GL_TXT_SetPixel(GLubyte *texture_data, int tex_w2, int x, int y, SDL_Color color)
{
    int dx, dy;

    for (dy = 0; dy < 2; ++dy)
        for (dx = 0; dx < 2; ++dx)
        {
            int idx = (((y * 2 + dy) * tex_w2) + x * 2 + dx) * 4;
            texture_data[idx + 0] = color.r;
            texture_data[idx + 1] = color.g;
            texture_data[idx + 2] = color.b;
            texture_data[idx + 3] = 255;
        }
}

void GL_TXT_UpdateScreen(void)
{
    int tex_w, tex_h, tex_w2, tex_h2;

    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);

    tex_w = TXT_SCREEN_W * FONT_CHAR_W;
    tex_h = TXT_SCREEN_H * FONT_CHAR_H + HeaderHeight();

    // We will scale software image by 2x
    // then scale back down for sharpness
    tex_w2 = tex_w * 2;
    tex_h2 = tex_h * 2;

    if (!gl_texture_data)
        gl_texture_data = malloc(tex_w2 * tex_h2 * 4);

    if (HeaderHeight())
    {
        int length = (int)strlen(header_title);
        int start_x;

        if (length > TXT_SCREEN_W)
            length = TXT_SCREEN_W;

        start_x = (TXT_SCREEN_W - length) * FONT_CHAR_W / 2;

        for (int y = 0; y < HeaderHeight(); ++y)
            for (int x = 0; x < tex_w; ++x)
                GL_TXT_SetPixel(gl_texture_data, tex_w2, x, y, palette->colors[TXT_COLOR_HEADER_BACKGROUND]);

        for (int i = 0; i < length; ++i)
        {
            const unsigned char *glyph = font->data + (unsigned char)header_title[i] * FONT_CHAR_H;

            for (int y = 0; y < (int)FONT_CHAR_H; ++y)
                for (int x = 0; x < (int)FONT_CHAR_W; ++x)
                    if (glyph[y] & (1 << x))
                        GL_TXT_SetPixel(gl_texture_data, tex_w2, start_x + i * FONT_CHAR_W + x, (HeaderHeight() - FONT_CHAR_H) / 2 + y, palette->colors[TXT_COLOR_HEADER_FOREGROUND]);
        }
    }

    for (int y = 0; y < TXT_SCREEN_H; y++) {
        for (int x = 0; x < TXT_SCREEN_W; x++) {
            unsigned char *p = &screendata[(y * TXT_SCREEN_W + x) * 2];
            unsigned char chr = p[0];
            unsigned char attr = p[1];
            int fg, bg;
            SDL_Color fg_col, bg_col;

            fg = attr & 0x0F;            // 16-color fg
            bg = (attr >> 4) & 0x0F;     // 16-color bg fixed here

            if (bg & 0x8)
            {
                // blinking

                bg &= ~0x8;

                if (((SDL_GetTicks() / BLINK_PERIOD) % 2) == 0)
                {
                    fg = bg;
                }
            }

            fg_col = palette->colors[fg];
            bg_col = palette->colors[bg];

            // Draw character pixels into screen_rgba
            for (int cy = 0; cy < (int)FONT_CHAR_H; cy++)
            {
                unsigned char row = font->data[chr * FONT_CHAR_H + cy];
                for (int cx = 0; cx < (int)FONT_CHAR_W; cx++)
                {
                    int bit = (row >> cx) & 1;
                    GLubyte r = bit ? fg_col.r : bg_col.r;
                    GLubyte g = bit ? fg_col.g : bg_col.g;
                    GLubyte b = bit ? fg_col.b : bg_col.b;

                    SDL_Color color = { r, g, b, 255 };
                    GL_TXT_SetPixel(gl_texture_data, tex_w2, x * FONT_CHAR_W + cx, HeaderHeight() + y * FONT_CHAR_H + cy, color);
                }
            }
        }
    }

    // Draw 2x texture
    if (gl_texture == 0)
    {
        glGenTextures(1, &gl_texture);
        glBindTexture(GL_TEXTURE_2D, gl_texture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, tex_w2, tex_h2, 0, GL_RGBA, GL_UNSIGNED_BYTE, gl_texture_data);
    }
    else
    {
        glBindTexture(GL_TEXTURE_2D, gl_texture);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, tex_w2, tex_h2, GL_RGBA, GL_UNSIGNED_BYTE, gl_texture_data);
    }

    // Draw 2x texture (image) normal size in window
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, gl_texture);

    glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex2f(0, 0);
        glTexCoord2f(1, 0); glVertex2f((GLfloat)tex_w, 0);
        glTexCoord2f(1, 1); glVertex2f((GLfloat)tex_w, (GLfloat)tex_h);
        glTexCoord2f(0, 1); glVertex2f(0, (GLfloat)tex_h);
    glEnd();

    glDisable(GL_TEXTURE_2D);

    SDL_GL_SwapWindow(TXT_SDLWindow);
}

void TXT_GetMousePosition(int *x, int *y)
{
    int window_w, window_h;
    float mouse_x, mouse_y;

    SDL_GetMouseState(&mouse_x, &mouse_y);
    *x = (int)mouse_x;
    *y = (int)mouse_y;

    // Translate mouse position from 'pixel' position into character position.
    // We are working here in screen coordinates and not pixels, since this is
    // what SDL_GetWindowSize() returns.
    SDL_GetWindowSize(TXT_SDLWindow, &window_w, &window_h);
    *x = ((*x) * TXT_SCREEN_W) / window_w;
    *y = ((*y) * TXT_SCREEN_H) / window_h;

    if (*x < 0)
    {
        *x = 0;
    }
    else if (*x >= TXT_SCREEN_W)
    {
        *x = TXT_SCREEN_W - 1;
    }
    if (*y < 0)
    {
        *y = 0;
    }
    else if (*y >= TXT_SCREEN_H)
    {
        *y = TXT_SCREEN_H - 1;
    }
}

//
// Translates the SDL key
//

// XXX: duplicate from doomtype.h
#define arrlen(array) (sizeof(array) / sizeof(*array))

static int TranslateScancode(SDL_Scancode scancode)
{
    switch (scancode)
    {
        case SDL_SCANCODE_LCTRL:
        case SDL_SCANCODE_RCTRL:
            return KEY_RCTRL;

        case SDL_SCANCODE_LSHIFT:
        case SDL_SCANCODE_RSHIFT:
            return KEY_RSHIFT;

        case SDL_SCANCODE_LALT:
            return KEY_LALT;

        case SDL_SCANCODE_RALT:
            return KEY_RALT;

        default:
            if (scancode < arrlen(scancode_translate_table))
            {
                return scancode_translate_table[scancode];
            }
            else
            {
                return 0;
            }
    }
}

static int TranslateKey(const SDL_KeyboardEvent *key)
{
    int translated;

    // We cheat here and make use of TranslateScancode. The range of keys
    // associated with printable characters is pretty contiguous, so if it's
    // inside that range we want the localized version of the key instead.
    translated = TranslateScancode(key->scancode);

    if (translated >= 0x20 && translated < 0x7f)
    {
        return key->key;
    }
    else
    {
        return translated;
    }
}

// Convert an SDL button index to textscreen button index.
//
// Note special cases because 2 == mid in SDL, 3 == mid in textscreen/setup

static int SDLButtonToTXTButton(int button)
{
    switch (button)
    {
        case SDL_BUTTON_LEFT:
            return TXT_MOUSE_LEFT;
        case SDL_BUTTON_RIGHT:
            return TXT_MOUSE_RIGHT;
        case SDL_BUTTON_MIDDLE:
            return TXT_MOUSE_MIDDLE;
        default:
            return TXT_MOUSE_BASE + button - 1;
    }
}

// Convert an SDL wheel motion to a textscreen button index.

static int SDLWheelToTXTButton(const SDL_MouseWheelEvent *wheel)
{
    if (wheel->y <= 0)
    {
        return TXT_MOUSE_SCROLLDOWN;
    }
    else
    {
        return TXT_MOUSE_SCROLLUP;
    }
}

static int MouseHasMoved(void)
{
    static int last_x = 0, last_y = 0;
    int x, y;

    TXT_GetMousePosition(&x, &y);

    if (x != last_x || y != last_y)
    {
        last_x = x; last_y = y;
        return 1;
    }
    else
    {
        return 0;
    }
}

signed int TXT_GetChar(void)
{
    SDL_Event ev;

    while (SDL_PollEvent(&ev))
    {
        // If there is an event callback, allow it to intercept this
        // event.

        if (event_callback != NULL)
        {
            if (event_callback(&ev, event_callback_data))
            {
                continue;
            }
        }

        // Process the event.

        switch (ev.type)
        {
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
                if (ev.button.button < TXT_MAX_MOUSE_BUTTONS)
                {
                    return SDLButtonToTXTButton(ev.button.button);
                }
                break;

            case SDL_EVENT_MOUSE_WHEEL:
                return SDLWheelToTXTButton(&ev.wheel);

            case SDL_EVENT_KEY_DOWN:
                switch (input_mode)
                {
                    case TXT_INPUT_RAW:
                        return TranslateScancode(ev.key.scancode);
                    case TXT_INPUT_NORMAL:
                        return TranslateKey(&ev.key);
                    case TXT_INPUT_TEXT:
                        // We ignore key inputs in this mode, except for a
                        // few special cases needed during text input:
                        if (ev.key.key == SDLK_ESCAPE
                         || ev.key.key == SDLK_BACKSPACE
                         || ev.key.key == SDLK_RETURN)
                        {
                            return TranslateKey(&ev.key);
                        }
                        break;
                }
                break;

            case SDL_EVENT_TEXT_INPUT:
                if (input_mode == TXT_INPUT_TEXT)
                {
                    // TODO: Support input of more than just the first char?
                    const char *p = ev.text.text;
                    int result = TXT_DecodeUTF8(&p);
                    // 0-127 is ASCII, but we map non-ASCII Unicode chars into
                    // a higher range to avoid conflicts with special keys.
                    return TXT_UNICODE_TO_KEY(result);
                }
                break;

            case SDL_EVENT_QUIT:
                // Quit = escape
                return 27;

            case SDL_EVENT_MOUSE_MOTION:
                if (MouseHasMoved())
                {
                    return 0;
                }
                // OpenGL - Stop ENDOOM from disappearing when moving the mouse
                break;

            // Force content resize on OpenGL
            case SDL_EVENT_WINDOW_RESIZED:
            case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
                if (is_opengl)
                {
                    SDL_GetWindowSizeInPixels(TXT_SDLWindow, &glwindow_w, &glwindow_h);
                    GL_TXT_SetupOrtho(glwindow_w, glwindow_h);
                }
                else
                {
                    UpdateLogicalPresentation();
                }
                break;

            // add controller support
            case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
                switch (ev.gbutton.button)
                {
                    case SDL_GAMEPAD_BUTTON_SOUTH:
                    case SDL_GAMEPAD_BUTTON_START:
                        return KEY_ENTER;

                    case SDL_GAMEPAD_BUTTON_EAST:
                        return 27; // escape

                    case SDL_GAMEPAD_BUTTON_DPAD_UP:
                        return KEY_UPARROW;

                    case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
                        return KEY_DOWNARROW;

                    case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
                        return KEY_LEFTARROW;

                    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
                        return KEY_RIGHTARROW;
                }
                break;

            case SDL_EVENT_GAMEPAD_ADDED:
            case SDL_EVENT_GAMEPAD_REMOVED:
                SDL_PushEvent(&ev);
                break;

            default:
                break;
        }
    }

    return -1;
}
