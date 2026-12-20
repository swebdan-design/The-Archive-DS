#include "gfx.h"
#include <string.h>
#include <stdlib.h>

static u8 fbmem[2][SW * SH] __attribute__((aligned(32)));
static u8 basemem[2][SW * SH] __attribute__((aligned(32)));
u8 *fb[2] = { fbmem[0], fbmem[1] };
static int bgid[2];
static u32 pal_rgb[2][256];
static int pal_n[2];
static bool dirty[2];
static bool paldirty[2];

static u16 to15(u32 rgb)
{
    return ((rgb >> 19) & 31) | (((rgb >> 11) & 31) << 5) | (((rgb >> 3) & 31) << 10);
}

static u32 from15(u16 c)
{
    u32 r = (c & 31) << 3, g = ((c >> 5) & 31) << 3, b = ((c >> 10) & 31) << 3;
    return (r << 16) | (g << 8) | b;
}

void gfx_init(void)
{
    videoSetMode(MODE_5_2D);
    videoSetModeSub(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);
    bgid[TOP] = bgInit(3, BgType_Bmp8, BgSize_B8_256x256, 0, 0);
    bgid[BOT] = bgInitSub(3, BgType_Bmp8, BgSize_B8_256x256, 0, 0);
    lcdMainOnTop();
    for (int s = 0; s < 2; s++) {
        pal_n[s] = 1;
        pal_rgb[s][0] = 0;
        memset(fb[s], 0, SW * SH);
        memset(basemem[s], 0, SW * SH);
        dirty[s] = paldirty[s] = true;
    }
}

void gfx_dirty(int s) { dirty[s] = true; }

void gfx_load(int s, const Image *img)
{
    decompress(img->lz, basemem[s], LZ77);
    pal_n[s] = 1;
    for (int i = 0; i < img->npal; i++)
        pal_rgb[s][pal_n[s]++] = from15(img->pal[i]);
    memcpy(fb[s], basemem[s], SW * SH);
    dirty[s] = paldirty[s] = true;
}

void gfx_clear(int s, u32 rgb)
{
    pal_n[s] = 1;
    u8 c = gfx_col(s, rgb);
    memset(basemem[s], c, SW * SH);
    memcpy(fb[s], basemem[s], SW * SH);
    dirty[s] = paldirty[s] = true;
}

void gfx_restore(int s)
{
    memcpy(fb[s], basemem[s], SW * SH);
    dirty[s] = true;
}

void gfx_restore_rect(int s, int x, int y, int w, int h)
{
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > SW) w = SW - x;
    if (y + h > SH) h = SH - y;
    if (w <= 0 || h <= 0) return;
    for (int j = 0; j < h; j++)
        memcpy(fb[s] + (y + j) * SW + x, basemem[s] + (y + j) * SW + x, w);
    dirty[s] = true;
}

u8 gfx_col(int s, u32 rgb)
{
    for (int i = 1; i < pal_n[s]; i++)
        if (pal_rgb[s][i] == rgb) return i;
    // compare at 15-bit precision too
    u16 c15 = to15(rgb);
    for (int i = 1; i < pal_n[s]; i++)
        if (to15(pal_rgb[s][i]) == c15) return i;
    if (pal_n[s] < 256) {
        pal_rgb[s][pal_n[s]] = rgb;
        paldirty[s] = true;
        return pal_n[s]++;
    }
    int best = 1, bd = 1 << 30;
    for (int i = 1; i < pal_n[s]; i++) {
        int dr = (int)((pal_rgb[s][i] >> 16) & 255) - (int)((rgb >> 16) & 255);
        int dg = (int)((pal_rgb[s][i] >> 8) & 255) - (int)((rgb >> 8) & 255);
        int db = (int)(pal_rgb[s][i] & 255) - (int)(rgb & 255);
        int d = dr * dr + dg * dg + db * db;
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}

void gfx_present(void)
{
    for (int s = 0; s < 2; s++) {
        if (paldirty[s]) {
            u16 *p = s == TOP ? BG_PALETTE : BG_PALETTE_SUB;
            for (int i = 0; i < pal_n[s]; i++) p[i] = to15(pal_rgb[s][i]);
            paldirty[s] = false;
        }
        if (dirty[s]) {
            DC_FlushRange(fb[s], SW * SH);
            dmaCopyWords(3, fb[s], bgGetGfxPtr(bgid[s]), SW * SH);
            dirty[s] = false;
        }
    }
}

void gfx_pixel(int s, int x, int y, u8 c)
{
    if ((unsigned)x < SW && (unsigned)y < SH) fb[s][y * SW + x] = c;
}

void gfx_rect(int s, int x, int y, int w, int h, u8 c)
{
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > SW) w = SW - x;
    if (y + h > SH) h = SH - y;
    if (w <= 0 || h <= 0) return;
    for (int j = 0; j < h; j++) memset(fb[s] + (y + j) * SW + x, c, w);
    dirty[s] = true;
}

void gfx_frame(int s, int x, int y, int w, int h, u8 c)
{
    gfx_rect(s, x, y, w, 1, c);
    gfx_rect(s, x, y + h - 1, w, 1, c);
    gfx_rect(s, x, y, 1, h, c);
    gfx_rect(s, x + w - 1, y, 1, h, c);
}

void gfx_line(int s, int x0, int y0, int x1, int y1, u8 c)
{
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        gfx_pixel(s, x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
    dirty[s] = true;
}

void gfx_thick_line(int s, int x0, int y0, int x1, int y1, u8 c)
{
    gfx_line(s, x0, y0, x1, y1, c);
    gfx_line(s, x0 + 1, y0, x1 + 1, y1, c);
    gfx_line(s, x0, y0 + 1, x1, y1 + 1, c);
}

void gfx_circle(int s, int cx, int cy, int r, u8 c)
{
    int x = r, y = 0, err = 1 - r;
    while (x >= y) {
        gfx_pixel(s, cx + x, cy + y, c); gfx_pixel(s, cx - x, cy + y, c);
        gfx_pixel(s, cx + x, cy - y, c); gfx_pixel(s, cx - x, cy - y, c);
        gfx_pixel(s, cx + y, cy + x, c); gfx_pixel(s, cx - y, cy + x, c);
        gfx_pixel(s, cx + y, cy - x, c); gfx_pixel(s, cx - y, cy - x, c);
        y++;
        if (err < 0) err += 2 * y + 1;
        else { x--; err += 2 * (y - x) + 1; }
    }
    dirty[s] = true;
}

void gfx_disc(int s, int cx, int cy, int r, u8 c)
{
    for (int y = -r; y <= r; y++) {
        int w = 0;
        while ((w + 1) * (w + 1) + y * y <= r * r + r) w++;
        gfx_rect(s, cx - w, cy + y, 2 * w + 1, 1, c);
    }
}

void gfx_curve(int s, int x0, int y0, int x1, int y1, int sag, u8 c)
{
    int px = x0, py = y0;
    for (int i = 1; i <= 16; i++) {
        int t = i * 256 / 16;
        int mx = (x0 + x1) / 2, my = (y0 + y1) / 2 + sag;
        int a = (256 - t) * (256 - t), b = 2 * (256 - t) * t, d = t * t;
        int x = (a * x0 + b * mx + d * x1) >> 16;
        int y = (a * y0 + b * my + d * y1) >> 16;
        gfx_thick_line(s, px, py, x, y, c);
        px = x; py = y;
    }
}

static int glyph(int s, int x, int y, char ch, u8 c, int scale)
{
    if (ch < 32 || ch > 126) ch = '?';
    if (ch >= 'a' && ch <= 'z') ch -= 32;
    const u8 *rows = font_rows + (ch - 32) * 8;
    for (int j = 0; j < 8; j++) {
        u8 r = rows[j];
        for (int i = 0; i < 8; i++)
            if (r & (1 << i)) {
                if (scale == 1) gfx_pixel(s, x + i, y + j, c);
                else gfx_rect(s, x + i * scale, y + j * scale, scale, scale, c);
            }
    }
    return font_widths[ch - 32] * scale;
}

int gfx_text_w(const char *str)
{
    int w = 0, best = 0;
    for (; *str; str++) {
        if (*str == '\n') { if (w > best) best = w; w = 0; continue; }
        char ch = *str;
        if (ch >= 'a' && ch <= 'z') ch -= 32;
        if (ch < 32 || ch > 126) ch = '?';
        w += font_widths[ch - 32];
    }
    return w > best ? w : best;
}

static int text_scaled(int s, int x, int y, const char *str, u8 c, int scale)
{
    int x0 = x, best = 0;
    for (; *str; str++) {
        if (*str == '\n') { if (x - x0 > best) best = x - x0; x = x0; y += 8 * scale; continue; }
        x += glyph(s, x, y, *str, c, scale);
    }
    dirty[s] = true;
    return (x - x0) > best ? x - x0 : best;
}

int gfx_text(int s, int x, int y, const char *str, u8 c) { return text_scaled(s, x, y, str, c, 1); }
int gfx_text2(int s, int x, int y, const char *str, u8 c) { return text_scaled(s, x, y, str, c, 2); }

// word wrap; returns number of lines
static int wrap_impl(int s, int x, int y, int w, const char *str, u8 c, int lh, bool draw)
{
    char line[96];
    int lines = 0;
    const char *p = str;
    while (*p) {
        int len = 0, lastsp = -1, lw = 0;
        const char *q = p;
        while (*q && *q != '\n') {
            char ch = *q;
            if (ch >= 'a' && ch <= 'z') ch -= 32;
            if (ch < 32 || ch > 126) ch = '?';
            int cw = font_widths[ch - 32];
            if (lw + cw > w && len > 0) break;
            if (*q == ' ') lastsp = len;
            if (len < 95) line[len++] = *q;
            lw += cw;
            q++;
        }
        if (*q && *q != '\n' && lastsp > 0) {
            len = lastsp;
            q = p + lastsp + 1;
        } else if (*q == '\n') {
            q++;
        }
        line[len] = 0;
        if (draw) gfx_text(s, x, y + lines * lh, line, c);
        lines++;
        p = q;
        while (*p == ' ') p++;
    }
    return lines;
}

int gfx_wrap(int s, int x, int y, int w, const char *str, u8 c, int lh) { return wrap_impl(s, x, y, w, str, c, lh, true); }
int gfx_wrap_count(int w, const char *str) { return wrap_impl(0, 0, 0, w, str, 0, 8, false); }

void gfx_sprite(int s, const u8 *map, int w, int h, int x, int y, int scale, const u8 *rolecol, bool mirror)
{
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) {
            u8 r = map[j * w + (mirror ? w - 1 - i : i)];
            if (!r) continue;
            if (scale == 1) gfx_pixel(s, x + i, y + j, rolecol[r]);
            else gfx_rect(s, x + i * scale, y + j * scale, scale, scale, rolecol[r]);
        }
    dirty[s] = true;
}

void gfx_bake(int s)
{
    memcpy(basemem[s], fb[s], SW * SH);
}

u8 gfx_base_px(int s, int x, int y) { return basemem[s][y * SW + x]; }
u32 gfx_rgb(int s, u8 idx) { return pal_rgb[s][idx]; }
