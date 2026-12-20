#include <stdlib.h>
// The Archive - a Synth Centric game for Nintendo DS.
#include <nds.h>
#include <fat.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "game.h"

SaveData save;
bool save_ok;
u32 kdown, kheld, kup;
bool tdown, theld, tup;
int tx, ty, tpx, tpy;
u32 frame;
s8 *field_slot[3];
bool field_have[3];
s8 *note_slot[4];
bool note_have[4];

#define SAVE_MAGIC 0x41524348
static const char *save_paths[] = { "fat:/the-archive.sav", "sd:/the-archive.sav", "/the-archive.sav" };
static const char *save_path;

static const u32 ATTIC[4] = { 0x1f1e1d, 0x5c5a58, 0xa8a6a3, 0xe8e6e3 };

// ------------------------------------------------------------------ input
void input_update(void)
{
    scanKeys();
    kdown = keysDown();
    kheld = keysHeld();
    kup = keysUp();
    touchPosition tp;
    bool was = theld;
    theld = (kheld & KEY_TOUCH) != 0;
    if (theld) {
        touchRead(&tp);
        tx = tp.px;
        ty = tp.py;
    }
    tdown = theld && !was;
    tup = !theld && was;
    if (tdown) { tpx = tx; tpy = ty; }
}

bool tap_in(int x, int y, int w, int h) { return tdown && tx >= x && tx < x + w && ty >= y && ty < y + h; }
bool held_in(int x, int y, int w, int h) { return theld && tx >= x && tx < x + w && ty >= y && ty < y + h; }
bool any_advance(void) { return (kdown & (KEY_A | KEY_B)) || tdown; }

Pal4 pal4(int s, const u32 *pal)
{
    Pal4 p;
    for (int i = 0; i < 4; i++) p.c[i] = gfx_col(s, pal[i]);
    return p;
}

void ui_box(int s, int x, int y, int w, int h, u8 bg, u8 fg)
{
    gfx_rect(s, x, y, w, h, bg);
    gfx_frame(s, x, y, w, h, fg);
}

bool ui_button(int x, int y, int w, int h, const char *label, u8 bg, u8 fg, bool lit)
{
    gfx_rect(BOT, x, y, w, h, lit ? fg : bg);
    gfx_frame(BOT, x, y, w, h, fg);
    int tw = gfx_text_w(label);
    gfx_text(BOT, x + (w - tw) / 2, y + (h - 6) / 2, label, lit ? bg : fg);
    return tap_in(x, y, w, h);
}

// ------------------------------------------------------------------ hero
typedef struct { int x, y, pose; bool mirror; } Place;
static const Place PLACE[NROOMS + 1] = {
    { 37, 47, POSE_FRONT, 0 }, { 101, 45, POSE_SIDE, 1 }, { 58, 47, POSE_FRONT, 0 }, { 8, 47, POSE_SIDE, 0 },
    { 28, 46, POSE_FRONT, 0 }, { 8, 46, POSE_FRONT, 0 }, { 100, 46, POSE_FRONT, 0 }, { 102, 46, POSE_FRONT, 0 },
    { 104, 46, POSE_SIDE, 1 }, { 56, 48, POSE_SIT, 0 }, { 56, 52, POSE_BACK, 0 }, { 10, 46, POSE_SIDE, 0 },
    { 14, 46, POSE_FRONT, 0 }, { 22, 47, POSE_FRONT, 0 },
    { 26, 47, POSE_FRONT, 0 }, // attic
};

static const u8 *hero_map(int pose)
{
    if (save.hero == 0) {
        switch (pose) { case POSE_BACK: return spr_girl_back; case POSE_SIDE: return spr_girl_side;
                        case POSE_WALK: return spr_girl_walk; case POSE_SIT: return spr_girl_sit; default: return spr_girl_front; }
    }
    switch (pose) { case POSE_BACK: return spr_boy_back; case POSE_SIDE: return spr_boy_side;
                    case POSE_WALK: return spr_boy_walk; case POSE_SIT: return spr_boy_sit; default: return spr_boy_front; }
}

void draw_hero(int s, int x, int y, int pose, bool mirror, const u8 *rolecol, int scale)
{
    gfx_sprite(s, hero_map(pose), 16, 16, x, y, scale, rolecol, mirror);
}

static void roles_from(int s, const u32 *pal, u8 *rc)
{
    Pal4 p = pal4(s, pal);
    rc[0] = 0; rc[1] = p.c[0]; rc[2] = p.c[1]; rc[3] = p.c[1]; rc[4] = p.c[2];
    rc[5] = p.c[2]; rc[6] = p.c[3]; rc[7] = p.c[3]; rc[8] = p.c[2]; rc[9] = p.c[2];
}

void hero_roles(int r, u8 *rc)
{
    const u32 *pal = r < NROOMS ? ROOMS[r].pal : ATTIC;
    roles_from(TOP, pal, rc);
    if (r == 4) { u8 a = gfx_col(TOP, 0xc8312b), b = gfx_col(TOP, 0x2f8f4e), c = gfx_col(TOP, 0xe5b53a);
                  rc[1] = rc[2] = rc[3] = a; rc[4] = rc[5] = b; rc[6] = rc[7] = c; }
    if (r == 8) { u8 a = gfx_col(TOP, 0xd43a9a), b = gfx_col(TOP, 0x19c3d6), c = gfx_col(TOP, 0xf4f4f4);
                  rc[1] = rc[2] = rc[3] = a; rc[4] = rc[5] = b; rc[6] = rc[7] = c; }
    if (r == 9) { Pal4 p = pal4(TOP, pal); rc[1] = rc[2] = rc[3] = p.c[0]; rc[4] = p.c[1]; }
    if (r == 10) { u8 a = gfx_col(TOP, 0xf2a93b), b = gfx_col(TOP, 0x2a9d8f), c = gfx_col(TOP, 0xd8cfbd);
                   rc[1] = a; rc[2] = rc[3] = rc[4] = rc[5] = b; rc[6] = rc[7] = c; }
}

static const Image *TOPIMG[NROOMS] = { &img_top_00, &img_top_01, &img_top_02, &img_top_03, &img_top_04, &img_top_05, &img_top_06,
                                       &img_top_07, &img_top_08, &img_top_09, &img_top_10, &img_top_11, &img_top_12, &img_top_13 };

static int top_loaded = -2;
void top_room(int r)
{
    if (top_loaded != r) {
        gfx_load(TOP, r < NROOMS ? TOPIMG[r] : &img_top_attic);
        u8 rc[10];
        hero_roles(r, rc);
        const Place *p = &PLACE[r < NROOMS ? r : NROOMS];
        draw_hero(TOP, p->x * 2, p->y * 2, p->pose, p->mirror, rc, 2);
        // bake the hero into the base so restore keeps it
        top_loaded = r;
        gfx_bake(TOP);
    } else {
        gfx_restore(TOP);
    }
}

static int lum(u32 c) { return ((c >> 16) & 255) * 3 + ((c >> 8) & 255) * 6 + (c & 255); }

static void box_cols(int r, u8 *a, u8 *b)
{
    const u32 *pal = r < NROOMS ? ROOMS[r].pal : ATTIC;
    u32 bg = gfx_rgb(TOP, gfx_base_px(TOP, 20, 176));
    bool dark = lum(bg) < 1280;
    u32 ca = dark ? pal[3] : pal[0];
    if (abs(lum(ca) - lum(bg)) < 600) ca = dark ? 0xffffff : 0x101010;
    u32 cb = r < NROOMS ? ROOMS[r].accent : pal[1];
    if (abs(lum(cb) - lum(bg)) < 500) cb = pal[1];
    if (abs(lum(cb) - lum(bg)) < 500) cb = ca;
    *a = gfx_col(TOP, ca);
    *b = gfx_col(TOP, cb);
}

void top_box_text(int r, const char *txt)
{
    u8 a, b;
    box_cols(r, &a, &b);
    gfx_restore_rect(TOP, 10, 146, 236, 36);
    int n = gfx_wrap_count(224, txt);
    if (n <= 3) gfx_wrap(TOP, 16, 150, 224, txt, a, 10);
    else gfx_wrap(TOP, 16, 148, 224, txt, a, n == 4 ? 8 : 7);
}

void top_checks(int r, const u8 *chk, const char *hint)
{
    u8 a, b;
    box_cols(r, &a, &b);
    gfx_restore_rect(TOP, 10, 146, 236, 36);
    if (chk[0] && chk[1] && chk[2]) {
        gfx_text(TOP, 16, 150, "ALL DONE. PLAY AS LONG AS YOU LIKE.", a);
        gfx_text(TOP, 16, 162, "PRESS START TO RECORD YOUR TRACK", (frame / 20) % 2 ? b : a);
        gfx_text(TOP, 16, 172, "TO THE MIXTAPE.", a);
        return;
    }
    for (int i = 0; i < 3; i++) {
        gfx_frame(TOP, 16, 149 + i * 11, 7, 7, a);
        if (chk[i]) gfx_rect(TOP, 18, 151 + i * 11, 3, 3, b);
        gfx_text(TOP, 28, 149 + i * 11, ROOMS[r].checks[i], chk[i] ? b : a);
    }
    if (hint && hint[0]) {
        int w = gfx_text_w(hint);
        u8 bg = fb[TOP][176 * SW + 20];
        gfx_rect(TOP, 240 - w - 6, 136, w + 8, 11, bg);
        gfx_frame(TOP, 240 - w - 6, 136, w + 8, 11, a);
        gfx_text(TOP, 240 - w - 2, 138, hint, b);
    }
}

// ------------------------------------------------------------------ save
static void save_defaults(void)
{
    memset(&save, 0, sizeof(save));
    save.magic = SAVE_MAGIC;
    save.version = 1;
    strcpy(save.name, "SAM");
}

static bool save_load(void)
{
    for (unsigned i = 0; i < sizeof(save_paths) / sizeof(*save_paths); i++) {
        FILE *f = fopen(save_paths[i], "rb");
        if (f) {
            SaveData tmp;
            size_t n = fread(&tmp, 1, sizeof(tmp), f);
            fclose(f);
            save_path = save_paths[i];
            if (n == sizeof(tmp) && tmp.magic == SAVE_MAGIC) { save = tmp; return true; }
            return false;
        }
    }
    return false;
}

void save_write(void)
{
    if (!save_ok) return;
    const char *paths[4] = { save_path, save_paths[0], save_paths[1], save_paths[2] };
    for (int i = 0; i < 4; i++) {
        if (!paths[i]) continue;
        FILE *f = fopen(paths[i], "wb");
        if (f) {
            fwrite(&save, 1, sizeof(save), f);
            fclose(f);
            save_path = paths[i];
            return;
        }
    }
}

// ------------------------------------------------------------------ states
enum { ST_TITLE, ST_HERO, ST_NAME, ST_STORY, ST_ATTIC, ST_INTRO, ST_PLAY, ST_DAW, ST_ZINE, ST_DAWVIEW, ST_MIXTAPE,
       ST_ZINES, ST_INDEX, ST_NOTEBOOK, ST_LIVE, ST_REVEAL, ST_LESSON, ST_CREDITS, ST_DRAW };
static int state = ST_TITLE, sub, room, page;
static bool entered;
static u8 chk[3];
static int timer;
static int mix_room = -1, mix_t;

static void go(int s) { state = s; entered = false; sub = 0; page = 0; timer = 0; }

int game_mixtape_room(void) { return mix_room; }

static int next_room(void)
{
    for (int i = 0; i < NROOMS; i++) if (!(save.done & (1 << i))) return i;
    return -1;
}

static bool room_open(int r) { return (save.done & (1 << r)) || r == next_room(); }

// paper card with Grandad on the bottom screen
static void grandad_card(int r, const char *line2)
{
    gfx_clear(BOT, 0xf1eee6);
    u8 ink = gfx_col(BOT, 0x1c1c1c), pen = gfx_col(BOT, 0x2d4fa3), grey = gfx_col(BOT, 0x9a9790);
    Pal4 p = pal4(BOT, ROOMS[r < NROOMS ? r : 0].pal);
    gfx_rect(BOT, 0, 0, 256, 22, ink);
    gfx_text(BOT, 8, 8, "GRANDAD'S NOTES", gfx_col(BOT, 0xf1eee6));
    u8 rc[10];
    rc[0] = 0; rc[1] = p.c[0]; rc[2] = p.c[1]; rc[3] = p.c[1]; rc[4] = p.c[2]; rc[5] = p.c[2]; rc[6] = p.c[3]; rc[7] = p.c[3]; rc[8] = p.c[2]; rc[9] = p.c[2];
    gfx_rect(BOT, 14, 34, 72, 72, p.c[3]);
    gfx_frame(BOT, 14, 34, 72, 72, ink);
    gfx_sprite(BOT, r >= 10 ? spr_grandad_portrait : spr_dan_portrait, 32, 32, 18, 38, 2, rc, false);
    if (r < NROOMS) {
        gfx_text(BOT, 98, 40, "ROOM", grey);
        char num[8];
        sprintf(num, "%d", r);
        gfx_text2(BOT, 98, 52, num, ink);
        gfx_text(BOT, 98, 74, ROOMS[r].name, ink);
        gfx_text(BOT, 98, 88, ROOMS[r].object, pen);
    }
    if (line2) gfx_wrap(BOT, 14, 120, 228, line2, ink, 10);
    gfx_text(BOT, 14, 176, "A / TAP: NEXT", grey);
}

static void draw_icon(int r, int x, int y, bool open)
{
    u8 d = gfx_col(BOT, ATTIC[0]), m = gfx_col(BOT, ATTIC[1]), l = gfx_col(BOT, ATTIC[3]);
    u8 a = open ? gfx_col(BOT, ROOMS[r].accent) : m;
    switch (r) {
    case 0: gfx_rect(BOT, x + 2, y + 6, 20, 12, a); gfx_rect(BOT, x + 8, y + 6, 1, 12, d); gfx_rect(BOT, x + 11, y + 9, 8, 2, d); break;
    case 1: gfx_disc(BOT, x + 12, y + 12, 10, d); gfx_disc(BOT, x + 12, y + 12, 7, a); gfx_rect(BOT, x + 11, y + 5, 2, 14, d); gfx_rect(BOT, x + 5, y + 11, 14, 2, d); break;
    case 2: gfx_rect(BOT, x + 6, y + 2, 12, 20, d); gfx_rect(BOT, x + 8, y + 5, 8, 5, a); gfx_disc(BOT, x + 12, y + 15, 3, a); break;
    case 3: gfx_curve(BOT, x + 3, y + 8, x + 21, y + 8, 12, a); gfx_rect(BOT, x + 1, y + 5, 4, 6, d); gfx_rect(BOT, x + 19, y + 5, 4, 6, d); break;
    case 4: gfx_disc(BOT, x + 12, y + 12, 10, d); gfx_circle(BOT, x + 12, y + 12, 7, m); gfx_disc(BOT, x + 12, y + 12, 3, a); break;
    case 5: for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) gfx_rect(BOT, x + 3 + i * 5, y + 3 + j * 5, 4, 4, (i + j) % 3 ? d : a); break;
    case 6: gfx_disc(BOT, x + 12, y + 12, 9, d); for (int i = 0; i < 5; i++) gfx_rect(BOT, x + 6 + i * 3, y + 10 + (i % 2) * 3, 2, 2, a); break;
    case 7: case 8: gfx_rect(BOT, x + 3, y + 3, 18, 18, d); gfx_rect(BOT, x + 7, y + 3, 10, 6, m); gfx_rect(BOT, x + 6, y + 13, 12, 7, r == 7 ? a : l); if (r == 8) gfx_rect(BOT, x + 7, y + 15, 10, 2, a); break;
    case 9: gfx_rect(BOT, x + 1, y + 6, 22, 13, d); gfx_rect(BOT, x + 3, y + 8, 18, 5, a); gfx_disc(BOT, x + 8, y + 15, 2, l); gfx_disc(BOT, x + 16, y + 15, 2, l); break;
    case 10: gfx_disc(BOT, x + 12, y + 12, 10, a); gfx_circle(BOT, x + 12, y + 12, 10, d); gfx_disc(BOT, x + 12, y + 12, 2, l); break;
    case 11: gfx_rect(BOT, x + 8, y + 4, 8, 14, a); gfx_rect(BOT, x + 9, y + 18, 6, 4, d); gfx_frame(BOT, x + 8, y + 4, 8, 14, d); break;
    case 12: gfx_rect(BOT, x + 4, y + 2, 16, 20, d); gfx_rect(BOT, x + 6, y + 4, 12, 15, a); gfx_circle(BOT, x + 12, y + 11, 3, l); break;
    case 13: gfx_circle(BOT, x + 8, y + 12, 5, a); gfx_circle(BOT, x + 8, y + 12, 4, a); gfx_rect(BOT, x + 12, y + 11, 10, 3, a); gfx_rect(BOT, x + 18, y + 14, 2, 4, a); break;
    }
}

static void draw_attic_bottom(void)
{
    gfx_clear(BOT, ATTIC[3]);
    Pal4 p = pal4(BOT, ATTIC);
    gfx_rect(BOT, 0, 0, 256, 20, p.c[0]);
    gfx_text(BOT, 8, 7, "GRANDAD'S BOX", p.c[3]);
    char buf[24];
    int n = 0;
    for (int i = 0; i < NROOMS; i++) if (save.done & (1 << i)) n++;
    sprintf(buf, "%d / 14", n);
    gfx_text(BOT, 248 - gfx_text_w(buf), 7, buf, p.c[2]);
    int nx = next_room();
    for (int i = 0; i < NROOMS; i++) {
        int c = i % 7, rr = i / 7;
        int x = 5 + c * 35, y = 26 + rr * 48;
        bool open = room_open(i), done = save.done & (1 << i);
        gfx_rect(BOT, x, y, 34, 44, open ? p.c[3] : p.c[2]);
        gfx_frame(BOT, x, y, 34, 44, p.c[0]);
        if (i == nx && (frame / 20) % 2) gfx_frame(BOT, x + 1, y + 1, 32, 42, gfx_col(BOT, ROOMS[i].accent));
        if (open) draw_icon(i, x + 5, y + 4, true);
        else gfx_text2(BOT, x + 12, y + 8, "?", p.c[1]);
        char num[4];
        sprintf(num, "%d", i);
        gfx_text(BOT, x + 3, y + 33, num, open ? p.c[0] : p.c[1]);
        if (done) { gfx_rect(BOT, x + 25, y + 33, 6, 6, gfx_col(BOT, ROOMS[i].accent)); gfx_frame(BOT, x + 25, y + 33, 6, 6, p.c[0]); }
    }
}

static int attic_buttons(void)
{
    Pal4 p = pal4(BOT, ATTIC);
    static const char *lbl[6] = { "DAW", "MIXTAPE", "ZINES", "INDEX", "NOTEBOOK", "SAVE" };
    int hit = -1;
    for (int i = 0; i < 6; i++) {
        int x = 5 + (i % 3) * 83, y = 128 + (i / 3) * 30;
        bool enabled = !(i == 4 && !(save.done & (1 << 2)));
        if (ui_button(x, y, 79, 24, enabled ? lbl[i] : "- - -", p.c[3], p.c[0], false) && enabled) hit = i;
    }
    return hit;
}

// DAW window on the top screen
static void draw_daw(int highlight, int t)
{
    gfx_clear(TOP, 0x1b1c1f);
    u8 bg2 = gfx_col(TOP, 0x26272b), wh = gfx_col(TOP, 0xf4f2ec), gr = gfx_col(TOP, 0x8a8880), dk = gfx_col(TOP, 0x1b1c1f);
    gfx_rect(TOP, 0, 0, 256, 18, wh);
    gfx_rect(TOP, 6, 5, 8, 8, dk);
    gfx_rect(TOP, 18, 5, 8, 8, highlight >= 0 && (t / 15) % 2 ? gfx_col(TOP, 0xe0342c) : dk);
    gfx_text(TOP, 34, 6, "ARCHIVE DAW", dk);
    char pos[16];
    sprintf(pos, "%03d.%d.1", (t / 120) % 999 + 1, (t / 30) % 4 + 1);
    gfx_text(TOP, 200, 6, pos, dk);
    gfx_rect(TOP, 0, 18, 70, 174, bg2);
    int y = 22;
    for (int r = 0; r < NROOMS; r++) {
        bool have = (save.done & (1 << r)) || r == highlight;
        u8 c = gfx_col(TOP, ROOMS[r].accent);
        if (!have) { gfx_rect(TOP, 2, y, 66, 10, dk); gfx_frame(TOP, 74, y, 178, 10, bg2); y += 12; continue; }
        gfx_rect(TOP, 2, y, 66, 10, c);
        gfx_text(TOP, 4, y + 2, ROOMS[r].name, dk);
        for (int k = 0; k < 5; k++) {
            int cx = 74 + ((r * 37 + k * 41) % 150), cw = 14 + ((r * 13 + k * 7) % 30);
            if (cx + cw > 252) cw = 252 - cx;
            gfx_rect(TOP, cx, y + 1, cw, 8, c);
        }
        if (r == highlight) gfx_frame(TOP, 1, y - 1, 253, 12, wh);
        y += 12;
    }
    int ph = 74 + (t * 2) % 178;
    gfx_rect(TOP, ph, 18, 1, 170, wh);
    (void)gr;
}

static void zine_page(int r, int pg)
{
    gfx_clear(BOT, 0x1c1c1c);
    u8 paper = gfx_col(BOT, 0xf1eee6), ink = gfx_col(BOT, 0x1c1c1c), grey = gfx_col(BOT, 0x9a9790), pen = gfx_col(BOT, 0x2d4fa3);
    gfx_rect(BOT, 6, 2, 244, 188, paper);
    gfx_rect(BOT, 12, 6, 232, 18, ink);
    gfx_text2(BOT, 16, 8, "NOISE FLOOR", paper);
    char num[8];
    sprintf(num, "#%d", r);
    gfx_text(BOT, 236 - gfx_text_w(num), 12, num, grey);
    gfx_text(BOT, 14, 30, ROOMS[r].zine_title, ink);
    gfx_rect(BOT, 14, 39, 228, 1, grey);
    gfx_wrap(BOT, 14, 45, 228, ROOMS[r].zine[pg], ink, 10);
    int npages = 0;
    while (npages < 3 && ROOMS[r].zine[npages]) npages++;
    char pn[16];
    sprintf(pn, "%d/%d", pg + 1, npages);
    gfx_text(BOT, 226, 178, pn, grey);
    if (pg == npages - 1) gfx_text(BOT, 14, 178, "-- GRANDAD", pen);
}

static void index_top(int r)
{
    gfx_clear(TOP, 0xf4f1ea);
    u8 ink = gfx_col(TOP, 0x2b2b2b), acc = gfx_col(TOP, 0x8a2e2e), stone = gfx_col(TOP, 0xb9b2a3), paper = gfx_col(TOP, 0xf4f1ea);
    gfx_rect(TOP, 0, 0, 256, 20, acc);
    char hd[40];
    sprintf(hd, "ARCHIVE INDEX  ROOM %d", r);
    gfx_text(TOP, 8, 7, hd, paper);
    gfx_text(TOP, 8, 26, ROOMS[r].name, ink);
    gfx_rect(TOP, 8, 35, 240, 1, stone);
    int y = 42;
    for (int i = 0; i < 8 && ROOMS[r].index[i]; i++) {
        char buf[96];
        strncpy(buf, ROOMS[r].index[i], 95);
        buf[95] = 0;
        char *a = buf, *b = strchr(a, '|'), *c = b ? strchr(b + 1, '|') : NULL;
        if (b) *b = 0;
        if (c) *c = 0;
        gfx_text(TOP, 8, y, a, acc);
        gfx_text(TOP, 48, y, b ? b + 1 : "", ink);
        if (c && c[1]) gfx_text(TOP, 48, y + 8, c + 1, gfx_col(TOP, 0x6e675c));
        y += 18;
    }
    gfx_text(TOP, 8, 182, "DATES AND NAMES: DRAFT, PENDING FACT-CHECK", stone);
}

// ------------------------------------------------------------------ live set + ending
extern int lab_notes;   // counted by the Lab room
static void draw_live_top(int t, int vibe)
{
    gfx_clear(TOP, 0x111111);
    u8 gold = gfx_col(TOP, 0xe5b53a), red = gfx_col(TOP, 0xc8312b), grn = gfx_col(TOP, 0x2f8f4e), wood = gfx_col(TOP, 0x7a3e2a);
    u8 cream = gfx_col(TOP, 0xf3e9d2), orange = gfx_col(TOP, 0xe0a04b);
    for (int i = 0; i < 13; i++) {
        int x = 10 + i * 19, y = 10 + (int)(i < 6 ? i * 2 : (12 - i) * 2);
        gfx_disc(TOP, x, y, 2, (i + t / 15) % 3 == 0 ? gold : (i % 3 == 1 ? red : grn));
    }
    gfx_rect(TOP, 60, 70, 136, 30, wood);
    gfx_rect(TOP, 60, 70, 136, 3, orange);
    u8 rc[10] = { 0, gfx_col(TOP, 0x1d1a17), wood, wood, orange, orange, cream, cream, orange, orange };
    draw_hero(TOP, 112, 38, (t / 30) % 2 ? POSE_FRONT : POSE_WALK, false, rc, 2);
    u8 rc2[10] = { 0, gfx_col(TOP, 0x2a2a2a), gfx_col(TOP, 0x555555), gfx_col(TOP, 0x555555), gfx_col(TOP, 0x777777), gfx_col(TOP, 0x777777), gfx_col(TOP, 0x999999), gfx_col(TOP, 0x999999), 0, 0 };
    const u8 *crowd[5] = { spr_parent, spr_friend, spr_aria, spr_parent, spr_friend };
    for (int i = 0; i < 9; i++) {
        int x = 8 + i * 28, bob = ((t / 8 + i * 3) % 6 < 3 && vibe > i * 10) ? -2 : 0;
        const u8 *m = i == 2 ? spr_friend : i == 6 ? spr_parent : i == 4 ? spr_aria : crowd[i % 5];
        gfx_sprite(TOP, m, 16, 16, x, 112 + bob, 2, (i == 2 || i == 6 || i == 4) ? rc : rc2, i > 4);
    }
    gfx_rect(TOP, 8, 160, 240, 12, gfx_col(TOP, 0x2a2a2a));
    gfx_rect(TOP, 10, 162, vibe * 236 / 100, 8, gold);
    gfx_text(TOP, 10, 176, "VIBE", cream);
    char s[24];
    sprintf(s, "%d:%02d", (45 * 60 - t) / 3600, ((45 * 60 - t) / 60) % 60);
    gfx_text(TOP, 220, 176, s, cream);
}

// ------------------------------------------------------------------ main loop
static int name_len;
static void hero_select(void);

int main(void)
{
    defaultExceptionHandler();
    gfx_init();
    BG_PALETTE[0] = RGB15(3,3,2); BG_PALETTE_SUB[0] = RGB15(3,3,2);
    audio_init();
    BG_PALETTE[0] = RGB15(3,3,2); BG_PALETTE_SUB[0] = RGB15(3,3,2);
    save_defaults();
    save_ok = fatInitDefault();
    BG_PALETTE[0] = RGB15(3,3,2); BG_PALETTE_SUB[0] = RGB15(3,3,2);
    bool loaded = save_ok && save_load();
    for (int i = 0; i < 3; i++) field_slot[i] = memalign(4, FIELD_LEN);
    for (int i = 0; i < 4; i++) note_slot[i] = memalign(4, FIELD_LEN);
    {
        Sample *fs[3] = { &S_birds, &S_gate, &S_rain };
        for (int i = 0; i < 3; i++) {
            int n = fs[i]->len < FIELD_LEN ? fs[i]->len : FIELD_LEN;
            memset(field_slot[i], 0, FIELD_LEN);
            // resample generated sounds (11025 Hz) to the mic rate
            for (int k = 0; k < FIELD_LEN; k++) {
                int src = k * fs[i]->rate / MIC_RATE;
                field_slot[i][k] = src < fs[i]->len ? fs[i]->data[src] : 0;
            }
            DC_FlushRange(field_slot[i], FIELD_LEN);
            field_have[i] = loaded && (save.done & (1 << 2));
            (void)n;
        }
    }

#ifdef DEVSTATE
    save.magic = 0x41524348; strcpy(save.name, "DAN");
    save.done = save.recorded = save.zines = (1 << 13) - 1;
#ifdef DEVR
    room = DEVR;
#endif
    go(DEVSTATE);
#endif
#ifdef DEVROOM
    save.done = (1 << DEVROOM) - 1;
    room = DEVROOM;
    go(ST_PLAY);
#endif
    while (1) {
        input_update();
        frame++;
        save.frames++;
        Pal4 p;

        switch (state) {
        case ST_TITLE:
            if (!entered) {
                entered = true;
                top_loaded = -2;
                gfx_load(TOP, &img_title);
                gfx_clear(BOT, 0x1d1a17);
            }
            gfx_clear(BOT, 0x1d1a17);
            p = pal4(BOT, ROOMS[13].pal);
            gfx_text(BOT, 74, 30, "GRANDAD LEFT YOU A BOX.", p.c[3]);
            if (ui_button(48, 64, 160, 30, "NEW GAME", p.c[0], p.c[2], false) || (!loaded && (kdown & KEY_START))) {
                save_defaults();
                go(ST_HERO);
                break;
            }
            if (loaded) {
                if (ui_button(48, 104, 160, 30, "CONTINUE", p.c[0], p.c[3], false) || (kdown & KEY_START)) { go(save.finished ? ST_ATTIC : ST_ATTIC); break; }
            }
            gfx_text(BOT, 8, 172, save_ok ? "SAVE CARD FOUND" : "NO SAVE CARD: PROGRESS WON'T BE KEPT", p.c[1]);
            gfx_text(BOT, 200, 182, "V1.0", p.c[1]);
            break;

        case ST_HERO:
            hero_select();
            break;

        case ST_NAME: {
            if (!entered) { entered = true; name_len = strlen(save.name); }
            gfx_clear(BOT, ATTIC[3]);
            p = pal4(BOT, ATTIC);
            gfx_text(BOT, 8, 8, "WHAT'S YOUR NAME?", p.c[0]);
            ui_box(BOT, 8, 22, 240, 22, p.c[3], p.c[0]);
            gfx_text2(BOT, 14, 26, save.name, p.c[0]);
            if ((frame / 20) % 2) gfx_rect(BOT, 14 + gfx_text_w(save.name) * 2, 26, 2, 14, p.c[0]);
            for (int i = 0; i < 26; i++) {
                char l[2] = { 'A' + i, 0 };
                int x = 8 + (i % 9) * 27, y = 54 + (i / 9) * 28;
                if (ui_button(x, y, 24, 24, l, p.c[3], p.c[0], false) && name_len < 8) { save.name[name_len++] = l[0]; save.name[name_len] = 0; }
            }
            if (ui_button(170, 110, 78, 24, "DELETE", p.c[3], p.c[0], false) && name_len > 0) save.name[--name_len] = 0;
            if ((ui_button(8, 150, 240, 30, "THAT'S ME", p.c[0], p.c[3], false) || (kdown & KEY_START)) && name_len > 0) go(ST_STORY);
            break;
        }

        case ST_STORY:
            if (!entered) {
                entered = true;
                top_loaded = -2;
                top_room(NROOMS);
                gfx_clear(BOT, ATTIC[2]);
            }
            top_room(NROOMS);
            top_box_text(NROOMS, STORY_OPEN[page]);
            gfx_clear(BOT, ATTIC[2]);
            {
                u8 d = gfx_col(BOT, ATTIC[0]), m = gfx_col(BOT, ATTIC[1]), l = gfx_col(BOT, ATTIC[3]);
                u8 card = gfx_col(BOT, 0xc49a5a), cardd = gfx_col(BOT, 0x8a6a3a);
                gfx_rect(BOT, 58, 70, 140, 80, card);
                gfx_rect(BOT, 58, 70, 140, 8, cardd);
                gfx_rect(BOT, 116, 70, 24, 80, cardd);
                gfx_rect(BOT, 90, 100, 76, 24, l);
                gfx_frame(BOT, 90, 100, 76, 24, d);
                gfx_text(BOT, 98, 104, "START AT THE", d);
                gfx_text(BOT, 98, 113, "BEGINNING", m);
                gfx_text(BOT, 70, 170, "A / TAP: CONTINUE", d);
            }
            if (any_advance()) {
                page++;
                if (!STORY_OPEN[page]) { save_write(); go(ST_ATTIC); }
            }
            break;

        case ST_ATTIC: {
            if (!entered) { entered = true; audio_stop_all(); top_loaded = -2; }
            top_room(NROOMS);
            int nx = next_room();
            char msg[160];
            if (save.finished) sprintf(msg, "%s, the last page of Noise Floor is yours. Every room is still here to play.", save.name);
            else if (nx == 0) sprintf(msg, "%s, open the box. Tap the first object to begin.", save.name);
            else if (nx == 13) sprintf(msg, "There's only one thing left in the box: a key.");
            else sprintf(msg, "Next in the box: %s. Tap it to open its room.", ROOMS[nx].object);
            top_box_text(NROOMS, msg);
            draw_attic_bottom();
            for (int i = 0; i < NROOMS; i++) {
                int c = i % 7, rr = i / 7;
                if (tap_in(5 + c * 35, 26 + rr * 48, 34, 44) && room_open(i)) { room = i; go(ST_INTRO); }
            }
            int b = attic_buttons();
            if (b == 0) go(ST_DAWVIEW);
            if (b == 1) go(ST_MIXTAPE);
            if (b == 2) go(ST_ZINES);
            if (b == 3) go(ST_INDEX);
            if (b == 4) go(ST_NOTEBOOK);
            if (b == 5) { save_write(); timer = 90; }
            if (kdown & KEY_A && nx >= 0) { room = nx; go(ST_INTRO); }
            break;
        }

        case ST_INTRO:
            if (!entered) { entered = true; top_loaded = -2; }
            top_room(room);
            top_box_text(room, ROOMS[room].intro[page]);
            grandad_card(room, page == 0 ? "Listen to Grandad's notes, then try the machine." : NULL);
            if (any_advance()) {
                page++;
                if (!ROOMS[room].intro[page]) go(ST_PLAY);
            }
            break;

        case ST_PLAY:
            if (!entered) {
                entered = true;
                audio_stop_all();
                chk[0] = chk[1] = chk[2] = 0;
                if (save.done & (1 << room)) chk[0] = chk[1] = chk[2] = 1;
                ROOMDEF[room].enter(save.room[room]);
            }
            ROOMDEF[room].frame(save.room[room], chk);
            top_room(room);
            {
                bool all = chk[0] && chk[1] && chk[2];
                const char *hint = all ? NULL : "SELECT: BACK";
                top_checks(room, chk, hint);
                if (all && (kdown & KEY_START)) {
                    ROOMDEF[room].leave();
                    save.recorded |= 1 << room;
                    if (room == 13) go(ST_LIVE);
                    else go(ST_DAW);
                }
                if (kdown & KEY_SELECT) { ROOMDEF[room].leave(); audio_stop_all(); save_write(); go(ST_ATTIC); }
            }
            break;

        case ST_DAW:
            if (!entered) { entered = true; top_loaded = -2; audio_stop_all(); drum(D_CLAP, 90, 64); }
            timer++;
            draw_daw(room, timer);
            {
                u8 acc = gfx_col(TOP, ROOMS[room].accent), dk = gfx_col(TOP, 0x1b1c1f);
                if (timer > 20) {
                    gfx_rect(TOP, 72, 172, 180, 16, acc);
                    char s[48];
                    sprintf(s, "%s ADDED", ROOMS[room].daw);
                    gfx_text(TOP, 78, 177, s, dk);
                }
            }
            gfx_clear(BOT, 0x1b1c1f);
            {
                u8 wh = gfx_col(BOT, 0xf4f2ec), acc = gfx_col(BOT, ROOMS[room].accent);
                gfx_text(BOT, 16, 30, "YOUR TRACK IS ON THE MIXTAPE.", wh);
                gfx_text(BOT, 16, 50, "NEW IN YOUR DAW:", wh);
                gfx_text2(BOT, 16, 64, ROOMS[room].daw, acc);
                gfx_text(BOT, 16, 170, "A / TAP: READ NOISE FLOOR", wh);
            }
            if (timer > 30 && any_advance()) go(ST_ZINE);
            break;

        case ST_ZINE:
            if (!entered) { entered = true; top_loaded = -2; }
            top_room(room);
            top_box_text(room, page == 0 ? "A new issue of NOISE FLOOR, with Grandad's handwriting in the margins." : "Tap or press A to turn the page.");
            zine_page(room, page);
            if (any_advance() || (kdown & KEY_RIGHT)) {
                page++;
                if (!ROOMS[room].zine[page] || page >= 3) {
                    save.zines |= 1 << room;
                    save.done |= 1 << room;
                    if (room == 2) for (int i = 0; i < 3; i++) field_have[i] = true;
                    save_write();
                    go(ST_ATTIC);
                }
            }
            break;

        case ST_DAWVIEW:
            timer++;
            draw_daw(-1, timer);
            gfx_clear(BOT, 0x1b1c1f);
            {
                u8 wh = gfx_col(BOT, 0xf4f2ec);
                gfx_text(BOT, 12, 10, "YOUR DAW, BUILT ROOM BY ROOM", wh);
                int y = 26;
                for (int r = 0; r < NROOMS; r++) {
                    if (!(save.done & (1 << r))) continue;
                    gfx_rect(BOT, 12, y, 8, 8, gfx_col(BOT, ROOMS[r].accent));
                    gfx_text(BOT, 26, y + 1, ROOMS[r].daw, wh);
                    y += 11;
                }
                if (y == 26) gfx_text(BOT, 12, 30, "EMPTY. FINISH A ROOM TO ADD A PIECE.", wh);
                gfx_text(BOT, 12, 180, "B / TAP: BACK", gfx_col(BOT, 0x8a8880));
            }
            if (any_advance()) go(ST_ATTIC);
            break;

        case ST_MIXTAPE: {
            if (!entered) { entered = true; mix_room = -1; top_loaded = -2; }
            if (mix_room >= 0) { top_room(mix_room); top_box_text(mix_room, "Now playing. Tap the track again to stop."); }
            else { top_room(NROOMS); top_box_text(NROOMS, "Your mixtape. One track per room you've recorded."); }
            gfx_clear(BOT, 0x1d1d1f);
            u8 grey = gfx_col(BOT, 0x7a7a7a), lab = gfx_col(BOT, 0xe8e2d4), red = gfx_col(BOT, 0xc44536), dk = gfx_col(BOT, 0x1d1d1f);
            gfx_rect(BOT, 28, 6, 200, 70, grey);
            gfx_rect(BOT, 38, 12, 180, 34, lab);
            gfx_text(BOT, 48, 18, save.name, dk);
            gfx_text(BOT, 48 + gfx_text_w(save.name) + 1, 18, "'S ARCHIVE MIX", dk);
            gfx_rect(BOT, 38, 32, 180, 3, red);
            gfx_rect(BOT, 86, 46, 84, 18, dk);
            int ang = mix_room >= 0 ? frame : 0;
            for (int k = 0; k < 2; k++) {
                int cx = k ? 152 : 104;
                gfx_disc(BOT, cx, 55, 7, lab);
                gfx_disc(BOT, cx, 55, 2, dk);
                gfx_pixel(BOT, cx + ((ang / 4) % 2 ? 4 : -4), 55, dk);
            }
            for (int r = 0; r < NROOMS; r++) {
                int x = 6 + (r % 4) * 62, y = 86 + (r / 4) * 24;
                bool have = save.recorded & (1 << r);
                char s[24];
                sprintf(s, "%d %s", r, ROOMS[r].name);
                while (gfx_text_w(s) > 54) { int L = strlen(s); s[L - 1] = 0; }
                if (strlen(s) > 11) s[11] = 0;
                gfx_rect(BOT, x, y, 59, 20, mix_room == r ? red : dk);
                gfx_frame(BOT, x, y, 59, 20, have ? lab : grey);
                gfx_text(BOT, x + 3, y + 7, s, have ? lab : grey);
                if (have && tap_in(x, y, 59, 20)) {
                    audio_stop_all();
                    if (mix_room == r) mix_room = -1;
                    else { mix_room = r; mix_t = 0; }
                    top_loaded = -2;
                }
            }
            gfx_text(BOT, 6, 182, "B: BACK", grey);
            if (mix_room >= 0) { ROOMDEF[mix_room].play(save.room[mix_room], mix_t); mix_t++; }
            if (kdown & KEY_B) { audio_stop_all(); mix_room = -1; go(ST_ATTIC); }
            break;
        }

        case ST_ZINES:
            if (!entered) { entered = true; top_loaded = -2; sub = -1; }
            if (sub < 0) {
                top_room(NROOMS);
                top_box_text(NROOMS, "Grandad's Noise Floor issues. Tap one to read it again.");
                gfx_clear(BOT, 0xf1eee6);
                u8 ink = gfx_col(BOT, 0x1c1c1c), grey = gfx_col(BOT, 0x9a9790);
                gfx_text2(BOT, 12, 6, "NOISE FLOOR", ink);
                for (int r = 0; r < NROOMS; r++) {
                    int x = 8 + (r % 2) * 122, y = 28 + (r / 2) * 21;
                    bool have = save.zines & (1 << r);
                    char s[40];
                    sprintf(s, "#%d %s", r, have ? ROOMS[r].zine_title : "- - -");
                    if (strlen(s) > 19) s[19] = 0;
                    gfx_frame(BOT, x, y, 118, 18, have ? ink : grey);
                    gfx_text(BOT, x + 4, y + 6, s, have ? ink : grey);
                    if (have && tap_in(x, y, 118, 18)) { sub = r; page = 0; }
                }
                if (kdown & KEY_B) go(ST_ATTIC);
            } else {
                top_room(sub);
                top_box_text(sub, "A / tap: next page. B: back to the list.");
                zine_page(sub, page);
                if (kdown & KEY_B) sub = -1;
                else if (any_advance()) { page++; if (page >= 3 || !ROOMS[sub].zine[page]) sub = -1; }
            }
            break;

        case ST_INDEX:
            if (!entered) { entered = true; sub = 0; while (sub < NROOMS - 1 && !(save.done & (1 << sub))) sub++; }
            if (save.done & (1 << sub)) index_top(sub);
            else { gfx_clear(TOP, 0xf4f1ea); gfx_text(TOP, 40, 90, "FINISH A ROOM TO FILL THE INDEX", gfx_col(TOP, 0x2b2b2b)); }
            gfx_clear(BOT, 0xf4f1ea);
            {
                u8 ink = gfx_col(BOT, 0x2b2b2b), acc = gfx_col(BOT, 0x8a2e2e), stone = gfx_col(BOT, 0xb9b2a3);
                gfx_text(BOT, 8, 6, "ARCHIVE INDEX: TAP A ROOM", ink);
                for (int r = 0; r < NROOMS; r++) {
                    int x = 8 + (r % 2) * 122, y = 20 + (r / 2) * 22;
                    bool have = save.done & (1 << r);
                    gfx_rect(BOT, x, y, 118, 19, r == sub ? acc : gfx_col(BOT, 0xf4f1ea));
                    gfx_frame(BOT, x, y, 118, 19, have ? ink : stone);
                    gfx_text(BOT, x + 4, y + 6, have ? ROOMS[r].name : "- - -", r == sub ? gfx_col(BOT, 0xf4f1ea) : (have ? ink : stone));
                    if (have && tap_in(x, y, 118, 19)) sub = r;
                }
                gfx_text(BOT, 8, 180, "B: BACK", stone);
            }
            if (kdown & KEY_B) go(ST_ATTIC);
            break;

        case ST_NOTEBOOK: {
            static int sel, playing = -1, scape;
            static int sc_ch[4] = { -1, -1, -1, -1 };
            if (!entered) { entered = true; top_loaded = -2; sel = 0; playing = -1; scape = 0; page = rndn(6); }
            top_room(2);
            top_box_text(2, NOTEBOOK_PROMPTS[page]);
            gfx_clear(BOT, 0xdfe7ea);
            Pal4 q = pal4(BOT, ROOMS[2].pal);
            gfx_rect(BOT, 0, 0, 256, 20, q.c[0]);
            gfx_text(BOT, 8, 7, "FIELD NOTEBOOK", q.c[3]);
            time_t now = time(NULL);
            struct tm *tmv = localtime(&now);
            char tbuf[16];
            sprintf(tbuf, "%02d:%02d", tmv ? tmv->tm_hour : 0, tmv ? tmv->tm_min : 0);
            gfx_text(BOT, 248 - gfx_text_w(tbuf), 7, tbuf, q.c[2]);
            for (int i = 0; i < 4; i++) {
                int y = 28 + i * 26;
                char s[24];
                sprintf(s, "PAGE %d %s", i + 1, note_have[i] ? "RECORDED" : "EMPTY");
                if (ui_button(8, y, 150, 22, s, sel == i ? q.c[2] : q.c[3], q.c[0], false)) {
                    sel = i;
                    if (note_have[i]) {
                        audio_stop_all();
                        playing = pcm(note_slot[i], FIELD_LEN, MIC_RATE, 110, 64, false, 4);
                    }
                }
            }
            bool busy = mic_busy();
            if (ui_button(168, 28, 80, 48, busy ? "..." : "REC", q.c[0], q.c[3], busy) && !busy) {
                audio_stop_all();
                if (mic_start(note_slot[sel], FIELD_LEN)) note_have[sel] = true;
            }
            if (busy) gfx_rect(BOT, 168, 80, mic_level() * 80 / 128, 6, q.c[2]);
            if (ui_button(168, 92, 80, 40, scape ? "STOP" : "SCAPE", q.c[3], q.c[0], scape)) {
                scape = !scape;
                audio_stop_all();
                for (int i = 0; i < 4; i++) sc_ch[i] = -1;
                if (scape) {
                    static const int lens[4] = { FIELD_LEN, FIELD_LEN * 3 / 4, FIELD_LEN / 2, FIELD_LEN * 5 / 8 };
                    for (int i = 0; i < 4; i++)
                        if (note_have[i]) sc_ch[i] = pcm(note_slot[i], lens[i], MIC_RATE - i * 600, 80, 20 + i * 30, true, 30);
                    if (!note_have[0] && !note_have[1] && !note_have[2] && !note_have[3])
                        for (int i = 0; i < 3; i++) sc_ch[i] = pcm(field_slot[i], (FIELD_LEN * (4 - i) / 4) & ~3, MIC_RATE - i * 500, 70, 30 + i * 30, true, 30);
                }
            }
            gfx_text(BOT, 8, 138, "SOUNDSCAPE LOOPS EVERY PAGE AT A", q.c[0]);
            gfx_text(BOT, 8, 148, "DIFFERENT LENGTH. ASK BEFORE YOU", q.c[0]);
            gfx_text(BOT, 8, 158, "RECORD OTHER PEOPLE.", q.c[0]);
            if (ui_button(8, 170, 100, 18, "NEW PROMPT", q.c[3], q.c[0], false)) page = (page + 1) % 6;
            gfx_text(BOT, 190, 176, "B: BACK", q.c[1]);
            (void)playing;
            if (kdown & KEY_B) { audio_stop_all(); go(ST_ATTIC); }
            break;
        }

        case ST_LIVE:
            if (!entered) {
                entered = true;
                timer = 0;
                lab_notes = 0;
                ROOMDEF[13].enter(save.room[13]);
            }
            timer++;
            ROOMDEF[13].frame(save.room[13], chk);
            {
                int vibe = lab_notes * 2;
                if (vibe > 100) vibe = 100;
                draw_live_top(timer, vibe);
                if (timer == 1 || timer % 600 == 0) pcm(S_crowd.data, S_crowd.len, S_crowd.rate, 60, 64, false, 10);
                if (timer > 45 * 60 || (vibe >= 100 && timer > 20 * 60)) {
                    ROOMDEF[13].leave();
                    audio_stop_all();
                    pcm(S_crowd.data, S_crowd.len, S_crowd.rate, 120, 64, false, 10);
                    go(ST_REVEAL);
                }
            }
            break;

        case ST_REVEAL:
        case ST_LESSON: {
            const char **lines = state == ST_REVEAL ? LAB_REVEAL : LESSON;
            if (!entered) { entered = true; top_loaded = -2; }
            top_room(13);
            top_box_text(13, lines[page]);
            if (state == ST_REVEAL && page >= 2) {
                gfx_clear(BOT, 0xf3e9d2);
                u8 o = gfx_col(BOT, 0xe0a04b), k = gfx_col(BOT, 0x1d1a17), cr = gfx_col(BOT, 0xf3e9d2), br = gfx_col(BOT, 0x7a3e2a);
                gfx_rect(BOT, 24, 20, 172, 116, o);
                gfx_frame(BOT, 24, 20, 172, 116, k);
                gfx_frame(BOT, 25, 21, 170, 114, k);
                gfx_rect(BOT, 40, 36, 84, 60, k);
                gfx_circle(BOT, 82, 66, 24, o); gfx_circle(BOT, 82, 66, 14, cr); gfx_circle(BOT, 82, 66, 6, o);
                gfx_rect(BOT, 196, 72, 28, 8, k); gfx_rect(BOT, 220, 72, 8, 32, k); gfx_rect(BOT, 216, 100, 16, 16, cr); gfx_frame(BOT, 216, 100, 16, 16, k);
                gfx_rect(BOT, 40, 108, 140, 20, cr); gfx_frame(BOT, 40, 108, 140, 20, k);
                gfx_text2(BOT, 46, 111, "SYNTH CENTRIC", k);
                gfx_text(BOT, 24, 160, "...GRANDAD?", br);
            } else if (state == ST_LESSON) {
                grandad_card(13, NULL);
            } else {
                gfx_clear(BOT, 0x7a3e2a);
                gfx_text(BOT, 8, 178, "A / TAP: NEXT", gfx_col(BOT, 0xe0a04b));
            }
            if (any_advance()) {
                page++;
                if (!lines[page]) {
                    if (state == ST_REVEAL) go(ST_LESSON);
                    else go(ST_CREDITS);
                }
            }
            break;
        }

        case ST_CREDITS:
            if (!entered) {
                entered = true;
                top_loaded = -2;
                audio_stop_all();
                save.done |= 1 << 13;
                save.zines |= 1 << 13;
            }
            timer++;
            gfx_clear(TOP, 0x1d1a17);
            {
                u8 o = gfx_col(TOP, 0xe0a04b), cr = gfx_col(TOP, 0xf3e9d2);
                int y0 = 200 - timer / 2;
                for (int i = 0; CREDITS[i]; i++) {
                    int y = y0 + i * 14;
                    if (y < -10 || y > 192) continue;
                    int w = gfx_text_w(CREDITS[i]);
                    gfx_text(TOP, (256 - w) / 2, y, CREDITS[i], i == 0 ? o : cr);
                }
                if (timer % 90 == 1) {
                    static const int mel[8] = { 60, 64, 67, 72, 67, 64, 62, 67 };
                    int n = mel[(timer / 90) % 8];
                    int v = tone(W_EPIANO, 4, n, 70, 64, 60, 40);
                    tone_env(v, 2, 30, 60);
                    tone(W_SINE, 0, n - 24, 50, 64, 80, 40);
                }
            }
            gfx_clear(BOT, 0x1d1a17);
            gfx_text(BOT, 60, 90, "THANK YOU FOR LISTENING", gfx_col(BOT, 0xf3e9d2));
            if (timer > 60 * 26 || (timer > 120 && (kdown & (KEY_A | KEY_START)))) go(ST_DRAW);
            break;

        case ST_DRAW: {
            if (!entered) { entered = true; audio_stop_all(); }
            gfx_clear(TOP, 0x1c1c1c);
            {
                u8 paper = gfx_col(TOP, 0xf1eee6), grey = gfx_col(TOP, 0x9a9790);
                gfx_rect(TOP, 6, 2, 244, 188, paper);
                gfx_rect(TOP, 12, 6, 232, 18, gfx_col(TOP, 0x1c1c1c));
                gfx_text2(TOP, 16, 8, "NOISE FLOOR", paper);
                gfx_text(TOP, 210, 12, "#14", grey);
                gfx_wrap(TOP, 16, 40, 224, "THE LAST PAGE IS BLANK. GRANDAD LEFT IT FOR YOU. DRAW OR WRITE WHATEVER YOU WANT TO REMEMBER ABOUT MAKING MUSIC.", gfx_col(TOP, 0x1c1c1c), 12);
                gfx_text(TOP, 16, 170, "TOUCH: DRAW  B: CLEAR  START: KEEP IT", grey);
            }
            gfx_clear(BOT, 0xf1eee6);
            u8 ink = gfx_col(BOT, 0x1c1c1c);
            {
                static int lx = -1, ly = -1;
                if (theld) {
                    int x = tx / 2, y = ty / 2;
                    int x0 = lx < 0 ? x : lx, y0 = lx < 0 ? y : ly;
                    int steps = abs(x - x0) > abs(y - y0) ? abs(x - x0) : abs(y - y0);
                    if (steps < 1) steps = 1;
                    for (int i = 0; i <= steps; i++) {
                        int px = x0 + (x - x0) * i / steps, py = y0 + (y - y0) * i / steps;
                        for (int dy = 0; dy < 2; dy++) for (int dx = 0; dx < 2; dx++) {
                            int xx = px + dx, yy = py + dy;
                            if (xx >= 0 && yy >= 0 && xx < DRAW_W && yy < DRAW_H) save.drawing[(yy * DRAW_W + xx) / 8] |= 1 << ((yy * DRAW_W + xx) & 7);
                        }
                    }
                    lx = x; ly = y;
                } else lx = -1;
            }
            for (int y = 0; y < DRAW_H; y++)
                for (int x = 0; x < DRAW_W; x++)
                    if (save.drawing[(y * DRAW_W + x) / 8] & (1 << ((y * DRAW_W + x) & 7))) gfx_rect(BOT, x * 2, y * 2, 2, 2, ink);
            if (kdown & KEY_B) memset(save.drawing, 0, sizeof(save.drawing));
            if (kdown & KEY_START) { save.finished = 1; save_write(); go(ST_ATTIC); }
            break;
        }
        }

        audio_tick();
        swiWaitForVBlank();
        gfx_present();
    }
    return 0;
}

// hero choice
static void hero_select(void)
{
    if (!entered) { entered = true; top_loaded = -2; top_room(NROOMS); }
    top_room(NROOMS);
    top_box_text(NROOMS, "Who's clearing out Grandad's shed? Tap to choose.");
    gfx_clear(BOT, ATTIC[3]);
    Pal4 p = pal4(BOT, ATTIC);
    u8 rc[10];
    roles_from(BOT, ATTIC, rc);
    for (int h = 0; h < 2; h++) {
        int x = 24 + h * 116;
        ui_box(BOT, x, 20, 92, 120, p.c[3], p.c[0]);
        int old = save.hero;
        save.hero = h;
        draw_hero(BOT, x + 14, 34, (frame / 30) % 2 ? POSE_FRONT : POSE_WALK, false, rc, 4);
        save.hero = old;
        if (tap_in(x, 20, 92, 120)) { save.hero = h; go(ST_NAME); }
    }
    gfx_text(BOT, 90, 160, "TAP TO CHOOSE", p.c[1]);
}
