// The Archive - 8-bit bitmap graphics on both DS screens.
#pragma once
#include <nds.h>
#include <stdbool.h>
#include "assets.h"

#define SW 256
#define SH 192
#define TOP 0
#define BOT 1

extern u8 *fb[2];      // working frame buffers (RAM)

void gfx_init(void);
void gfx_load(int s, const Image *img);   // decompress art into base + fb, set palette
void gfx_clear(int s, u32 rgb);           // plain colour, no art
void gfx_restore(int s);                  // fb = base art
void gfx_restore_rect(int s, int x, int y, int w, int h);
void gfx_present(void);
void gfx_dirty(int s);
void gfx_bake(int s);
u8 gfx_base_px(int s, int x, int y);
u32 gfx_rgb(int s, u8 idx);                     // base = current fb

u8   gfx_col(int s, u32 rgb);             // palette index for an RGB colour (adds it if missing)
void gfx_pixel(int s, int x, int y, u8 c);
void gfx_rect(int s, int x, int y, int w, int h, u8 c);
void gfx_frame(int s, int x, int y, int w, int h, u8 c);
void gfx_line(int s, int x0, int y0, int x1, int y1, u8 c);
void gfx_thick_line(int s, int x0, int y0, int x1, int y1, u8 c);
void gfx_circle(int s, int cx, int cy, int r, u8 c);
void gfx_disc(int s, int cx, int cy, int r, u8 c);
void gfx_curve(int s, int x0, int y0, int x1, int y1, int sag, u8 c); // drooping cable

int  gfx_text(int s, int x, int y, const char *str, u8 c);       // returns width
int  gfx_text2(int s, int x, int y, const char *str, u8 c);      // double size
int  gfx_text_w(const char *str);
int  gfx_wrap(int s, int x, int y, int w, const char *str, u8 c, int lh); // returns lines drawn
int  gfx_wrap_count(int w, const char *str);

// role colours: index by role 1..9 (K H D C L S W E F); 0 = transparent
void gfx_sprite(int s, const u8 *map, int w, int h, int x, int y, int scale, const u8 *rolecol, bool mirror);
