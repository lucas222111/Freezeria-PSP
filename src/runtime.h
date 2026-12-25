/* Minimal 480x272 renderer. Source texels and the PSP framebuffer are ABGR. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdarg.h>
#ifdef __PSP__
#include <pspkernel.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <pspaudio.h>
#include <psppower.h>
#include <pspdebug.h>
PSP_MODULE_INFO("Freezeria", PSP_MODULE_USER, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER);
PSP_MAIN_THREAD_STACK_SIZE_KB(128);
PSP_HEAP_SIZE_KB(17408);
#endif
typedef uint32_t Color;
typedef struct {
    int offset, w, h;
} Image;
typedef struct {
    int offset, length;
} Sound;
typedef struct {
    const char *name;
    int size, mix, syrup, blend, count, top[4], places, place[6];
} Recipe;
#include "data.h"

enum {
    SELECT = 1,
    START = 8,
    UP = 16,
    RIGHT = 32,
    DOWN = 64,
    LEFT = 128,
    L = 256,
    R = 512,
    TRI = 4096,
    O = 8192,
    X = 16384,
    SQ = 32768
};
enum {
    CLICK = 6,
    CHIME,
    WRITE,
    CUP,
    ICE,
    DROP,
    PUMP,
    STOP,
    WHIP,
    GARNISH,
    HAPPY,
    SAD,
    PERFECT,
    END,
    COINS,
    ALARM,
    OPEN,
    BURN,
    SAUCE,
    SHAKE,
    BOOST,
    STARTMIX,
    BOING,
    GETSTAR
};
static uint8_t *pack;
static Color screen[272][480] __attribute__((aligned(64)));
/* A story panel and the cached stationary scenery are never visible together. */
static union {
    Color panel[272][362];
    Color pixels[272][480];
} stage __attribute__((aligned(64)));
enum { BG_NONE, BG_LOBBY, BG_MENU, BG_RANK, BG_REPORT, BG_ANNOUNCE };
static int backdrop;
static int reuseScene(int kind) {
    if (backdrop != kind)
        return 0;
    memcpy(screen, stage.pixels, sizeof(screen));
    return 1;
}
static int slideIndex = -1;
static void storeScene(int kind) {
    memcpy(stage.pixels, screen, sizeof(screen));
    backdrop = kind;
    slideIndex = -1;
}
static volatile int blenderAudio = -1;
static volatile int running = 1, music = -1, fx = -1, muted = 0;
static int tick, keys, pressed, repeat, analog;
static int min(int x, int y) {
    return x < y ? x : y;
}
static int max(int x, int y) {
    return x > y ? x : y;
}
static int clip(int v, int lo, int hi) {
    return min(hi, max(lo, v));
}
static void sound(int effect) {
    fx = effect;
}
static void input(int b, int axis) {
    static int hold;
    pressed = b & ~keys;
    keys = b;
    analog = axis;
    if (!(keys & 240) || (pressed & 240))
        hold = 0;
    repeat = pressed;
    if (++hold >= 12 && hold % 4 == 0)
        repeat |= keys & 240;
    tick = (tick + 1) % 900000;
}
static const char *fmt(const char *s, ...) {
    static char buf[8][96];
    static int idx;
    char *p = buf[idx++ & 7];
    va_list ap;
    va_start(ap, s);
    vsnprintf(p, 96, s, ap);
    va_end(ap);
    return p;
}
static const char *cash(int amount) {
    return fmt("$%d.%02d", amount / 100, amount % 100);
}
#define RGB(r, g, b) ((Color)((r) | ((g) << 8) | ((b) << 16) | 0xff000000u))
#define WHITE RGB(255, 255, 255)
#define INK RGB(40, 25, 49)
#define GOLD RGB(255, 214, 57)
#define RED RGB(211, 38, 52)
#define GREEN RGB(66, 176, 12)
#define BLUE RGB(19, 132, 221)
#define VIOLET RGB(158, 54, 202)
#define ORANGE RGB(241, 108, 16)
#define CREAMBG RGB(255, 245, 214)
static inline Color blend(Color a, Color b, unsigned f) {
    unsigned rb = 0xff00ff;
    return 0xff000000u | ((((a & rb) * (256 - f) + (b & rb) * f) >> 8) & rb) |
           ((((a & 0xff00) * (256 - f) + (b & 0xff00) * f) >> 8) & 0xff00);
}
static void rect(int x, int y, int w, int h, Color c) {
    int x1 = min(480, x + w), y1 = min(272, y + h);
    x = max(0, x);
    for (int j = max(0, y); j < y1; j++)
        for (int i = x; i < x1; i++)
            screen[j][i] = c;
}
static void pill(int x, int y, int w, int h, int r, Color c) {
    r = min(r, min(w / 2, h / 2));
    rect(x, y + r, w, h - 2 * r, c);
    int n = 0;
    for (int j = 0; j < r; j++) {
        while (n < r && (n + 1) * (n + 1) + (r - j - 1) * (r - j - 1) <= r * r)
            n++;
        rect(x + r - n, y + j, w - 2 * r + 2 * n, 1, c);
        rect(x + r - n, y + h - j - 1, w - 2 * r + 2 * n, 1, c);
    }
}
static void shade(void) {
    for (int y = 0; y < 272; y++)
        for (int x = 0; x < 480; x++)
            screen[y][x] = blend(screen[y][x], INK, 169);
}
static inline Color expand4444(unsigned u) {
    return ((u & 15) | ((u & 240) << 4) | ((u & 3840) << 8) | ((u & 61440) << 12)) * 17u;
}
static void blit(int i, int x, int y, int w, int h, Color tint) {
    Image a = images[i];
    const uint8_t *src = pack + a.offset;
    if (w < 1 || h < 1)
        return;
    int left = max(0, -x), right = min(w, 480 - x);
    if (left >= right)
        return;
    int compact =
        (i >= CAST && i < FONT) || (i >= RAIL && i < PANORAMA) || (i >= DIALOGUE && i < MIXROOM);
    /* Exact-size graphics and glyphs dominate the station HUD. Avoid the
       scaler, metadata checks and multiplies in those inner loops. */
    if (w == a.w && h == a.h) {
        for (int j = max(0, -y); j < min(h, 272 - y); j++) {
            Color *d = screen[y + j] + (x + left);
            int offset = j * w + left, n = right - left;
            if (i >= FONT) {
                const uint8_t *m = src + offset;
                for (int k = 0; k < n; k++)
                    if (m[k])
                        d[k] = m[k] == 255 ? tint : blend(d[k], tint, m[k]);
            } else if (compact) {
                const uint16_t *m = (const uint16_t *)src + offset;
                for (int k = 0; k < n; k++) {
                    unsigned z = m[k], alpha = z >> 12;
                    if (!alpha)
                        continue;
                    Color p =
                        tint ? tint
                             : 0xff000000u | (((z & 15) | ((z & 240) << 4) | ((z & 3840) << 8)) * 17u);
                    d[k] = alpha == 15 ? p : blend(d[k], p, alpha * 17);
                }
            } else {
                const Color *m = (const Color *)src + offset;
                for (int k = 0; k < n; k++) {
                    unsigned alpha = m[k] >> 24;
                    if (!alpha)
                        continue;
                    Color p = tint ? tint : m[k];
                    d[k] = alpha == 255 ? p : blend(d[k], p, alpha);
                }
            }
        }
        return;
    }
    int dx = (a.w << 16) / w, dy = (a.h << 16) / h;
    for (int j = max(0, -y); j < min(h, 272 - y); j++) {
        int row = a.w * ((j * dy + dy / 2) >> 16);
        Color *d = screen[y + j];
        for (int k = left; k < right; k++) {
            int pos = row + ((k * dx + dx / 2) >> 16);
            Color p;
            if (i >= FONT)
                p = ((Color)pack[a.offset + pos] << 24) | 0xffffffu;
            else if (compact) {
                unsigned u = ((const uint16_t *)src)[pos];
                p = expand4444(u);
            } else
                p = ((const Color *)src)[pos];
            unsigned alpha = p >> 24;
            if (!alpha)
                continue;
            if (tint)
                p = tint;
            d[k + x] = alpha == 255 ? p : blend(d[k + x], p, alpha);
        }
    }
}
static void draw(int i, int x, int y) {
    blit(i, x, y, images[i].w, images[i].h, 0);
}
static void center(int i, int x, int y) {
    draw(i, x - images[i].w / 2, y - images[i].h / 2);
}
static void scaled(int i, int x, int y, int w, int h) {
    blit(i, x - w / 2, y - h / 2, w, h, 0);
}
static void background(int i, int x, int y) {
    Image a = images[i];
    const Color *p = (const Color *)(pack + a.offset);
    if (!x && a.w == 480) {
        memcpy(screen[y], p, a.h * 480 * 4);
        return;
    }
    for (int j = 0; j < a.h; j++)
        memcpy(screen[j + y] + x, p + j * a.w, a.w * 4);
}
static int width(int font, const char *s) {
    int w = 0;
    while (*s) {
        int ch = (unsigned char)*s++;
        if (ch >= 32 && ch < 127)
            w += images[FONT + font * 95 + ch - 32].w;
    }
    return w;
}
static void text(int x, int y, int f, Color c, const char *s) {
    while (*s) {
        int ch = (unsigned char)*s++;
        if (ch < 32 || ch > 126)
            continue;
        int i = FONT + 95 * f + ch - 32;
        if (ch != ' ')
            blit(i, x, y, images[i].w, images[i].h, c);
        x += images[i].w;
    }
}
static void mid(int x, int y, int f, Color c, const char *s) {
    text(x - width(f, s) / 2, y, f, c, s);
}
static void title(int x, int y, int f, const char *s) {
    mid(x + 1, y + 2, f, INK, s);
    mid(x - 1, y, f, INK, s);
    mid(x + 1, y, f, INK, s);
    mid(x, y - 1, f, INK, s);
    mid(x, y, f, WHITE, s);
}
static void storyFrame(int n, int worker) {
    backdrop = BG_NONE;
    const short *v = camera[n];
    int pic = 2 * v[0] + worker;
    if (pic != slideIndex) {
        FILE *f = fopen("intro.dat", "rb");
        if (f) {
            fseek(f, (long)pic * sizeof(stage.panel), SEEK_SET);
            if (fread(stage.panel, 1, sizeof(stage.panel), f) == sizeof(stage.panel))
                slideIndex = pic;
            fclose(f);
        }
    }
    rect(0, 0, 480, 272, RGB(0, 0, 0));
    if (slideIndex != pic || v[3] <= 0 || v[4] <= 0)
        return;
    int dx = (362 << 16) / v[3];
    for (int y = 9; y < 232; y++) {
        int row = (y - v[2]) * 272 / v[4];
        if ((unsigned)row >= 272)
            continue;
        int r = max(0, 20 - min(y - 9, 231 - y)), edge = 9 + r * r / 35;
        for (int x = edge; x < 362 - edge; x++) {
            int col = ((x - v[1]) * dx) >> 16;
            if ((unsigned)col < 362)
                screen[y][59 + x] = stage.panel[row][col];
        }
    }
}
static int loadData(void) {
#ifdef WEB_TABLES
    bindWebTables();
#endif
    FILE *f = fopen("shop.dat", "rb");
    if (!f)
        return 0;
    pack = malloc(DATA_SIZE);
    int ok = pack && fread(pack, 1, DATA_SIZE, f) == DATA_SIZE && fgetc(f) == EOF;
    fclose(f);
    return ok;
}
#ifdef __PSP__
static int onExit(int a, int b, void *c) {
    running = 0;
    return 0;
}
static int callbacks(SceSize n, void *arg) {
    sceKernelRegisterExitCallback(sceKernelCreateCallback("Exit", onExit, NULL));
    sceKernelSleepThreadCB();
    return 0;
}
static int audioThread(SceSize n, void *arg) {
    static short buf[2][1024] __attribute__((aligned(64)));
    int channel = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, 1024, PSP_AUDIO_FORMAT_MONO);
    if (channel < 0)
        return 0;
    int motor = -1, rp = 0;
    int song = -1, effect = -1, mp = 0, ep = 0, side = 0;
    while (running) {
        if (motor != blenderAudio) {
            motor = blenderAudio;
            rp = 0;
        }
        if (song != music) {
            song = music;
            mp = 0;
        }
        if (fx >= 0) {
            effect = fx;
            fx = -1;
            ep = 0;
        }
        for (int i = 0; i < 1024; i += 4) {
            int v = 0;
            if (song >= 0) {
                Sound a = sounds[song];
                v = ((short *)(pack + a.offset))[mp++] / 3;
                if (mp >= a.length)
                    mp = 0;
            }
            if (motor >= 0) {
                Sound a = sounds[motor];
                v += ((short *)(pack + a.offset))[rp++] / 6;
                if (rp >= a.length)
                    rp = 0;
            }
            if (effect >= 0) {
                Sound a = sounds[effect];
                v += ((short *)(pack + a.offset))[ep++] * 2 / 3;
                if (ep >= a.length)
                    effect = -1;
            }
            for (int j = 0; j < 4; j++)
                buf[side][i + j] = muted ? 0 : clip(v, -32768, 32767);
        }
        sceAudioOutputBlocking(channel, PSP_AUDIO_VOLUME_MAX, buf[side]);
        side ^= 1;
    }
    sceAudioChRelease(channel);
    return 0;
}
static void thread(const char *name, SceKernelThreadEntry fn) {
    int id = sceKernelCreateThread(name, fn, 0x12, 0x4000, PSP_THREAD_ATTR_USER, NULL);
    if (id >= 0)
        sceKernelStartThread(id, 0, NULL);
}
static void present(void) {
    static int side = 0;
    Color *fb = (Color *)(0x44000000u + side * 512 * 272 * 4);
    for (int j = 0; j < 272; j++)
        memcpy(fb + j * 512, screen[j], 480 * 4);
    sceDisplayWaitVblankStart();
    sceDisplaySetFrameBuf(fb, 512, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_IMMEDIATE);
    side ^= 1;
}
#endif
