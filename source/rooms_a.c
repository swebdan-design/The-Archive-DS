// Rooms 0-4: Signals, Tape, Listening, Patch, Sound System
#include "rooms.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

// =================================================================== 0 SIGNALS
typedef struct { u8 init; u8 roll[8]; u8 fed; } S0;
static const int ROLLNOTE[8] = { 74, 72, 69, 67, 64, 62, 60, 57 };
static int r0_theremin = -1, r0_hold, r0_step;
static bool r0_feeding;
static Clock r0_clk;

void r00_enter(u8 *s)
{
    S0 *st = (S0 *)s;
    if (st->init != 2) { memset(st, 0, sizeof(*st)); st->init = 1; }
    gfx_load(BOT, &img_bot_00);
    r0_theremin = -1; r0_hold = 0; r0_feeding = false; r0_step = 0;
    clock_set(&r0_clk, 120);
}

static void r0_roll_tick(S0 *st)
{
    if (!clock_tick(&r0_clk) || (r0_clk.step & 1)) return;
    r0_step = (r0_clk.step / 2) & 7;
    for (int r = 0; r < 8; r++)
        if (st->roll[r0_step] & (1 << r)) {
            int v = tone(W_EPIANO, 4, ROLLNOTE[r], 85, 40 + r * 6, 8, 24);
            tone_env(v, 1, 18, 45);
        }
}

void r00_frame(u8 *s, u8 *chk)
{
    S0 *st = (S0 *)s;
    u8 dk = C(0x1a1410), br = C(0x5a3a22), tan = C(0xb08a5a), paper = C(0xf7efdc), cream = C(0xefe3c8);
    // theremin field
    gfx_restore_rect(BOT, 0, 20, 138, 120);
    bool in_field = theld && tx < 138 && ty > 20 && ty < 140;
    if (in_field) {
        int dx = tx - 78, dy = ty - 60;
        int d = 0;
        while ((d + 1) * (d + 1) <= dx * dx + dy * dy) d++;
        int hz = 1500 - d * 13;
        if (hz < 110) hz = 110;
        int vol = 40 + (140 - ty) / 2;
        if (vol > 110) vol = 110;
        if (!tone_alive(r0_theremin)) r0_theremin = tone(W_SINE, 0, 69, vol, 64, -1, 10);
        tone_hz(r0_theremin, hz + ((frame & 7) < 4 ? 3 : -3));
        tone_vol(r0_theremin, vol);
        r0_hold++;
        if (r0_hold > 90) chk[0] = 1;
        int pulse = (frame * 2) % 40;
        gfx_circle(BOT, 78, 60, d > 4 ? d : 4, br);
        gfx_circle(BOT, 78, 60, pulse + 4, tan);
        gfx_rect(BOT, tx - 3, ty - 3, 6, 6, dk);
        gfx_rect(BOT, tx + 3, ty - 1, 10, 2, dk);
    } else {
        if (r0_theremin >= 0) { tone_off(r0_theremin); r0_theremin = -1; }
        r0_hold = 0;
    }
    // roll
    gfx_rect(BOT, 142, 30, 100, 88, paper);
    int holes = 0;
    for (int c = 0; c < 8; c++) {
        bool cur = r0_feeding && c == r0_step;
        if (cur) gfx_rect(BOT, 145 + c * 12, 31, 11, 86, cream);
        for (int r = 0; r < 8; r++) {
            int x = 147 + c * 12, y = 33 + r * 10;
            if (st->roll[c] & (1 << r)) { gfx_rect(BOT, x, y, 7, 8, dk); holes++; }
            else gfx_pixel(BOT, x + 3, y + 4, tan);
        }
    }
    for (int c = 0; c < 8; c++)
        for (int r = 0; r < 8; r++)
            if (tap_in(145 + c * 12, 31 + r * 10, 12, 10)) {
                st->roll[c] ^= 1 << r;
                if (st->roll[c] & (1 << r)) { int v = tone(W_EPIANO, 4, ROLLNOTE[r], 80, 64, 6, 20); tone_env(v, 1, 14, 40); }
            }
    if (holes >= 4) chk[1] = 1;
    gfx_rect(BOT, 140, 120, 104, 6, br);
    bool b = ui_button(140, 152, 104, 26, r0_feeding ? "STOP ROLL" : "FEED ROLL", dk, cream, r0_feeding);
    if (b || (kdown & KEY_A)) { r0_feeding = !r0_feeding; clock_set(&r0_clk, 120); }
    if (r0_feeding) {
        r0_roll_tick(st);
        if (holes > 0 && r0_clk.step >= 16) { chk[2] = 1; st->fed = 1; }
    }
    (void)tan;
}

void r00_play(u8 *s, int t)
{
    if (t == 0) clock_set(&r0_clk, 120);
    r0_roll_tick((S0 *)s);
}
void r00_leave(void) { if (r0_theremin >= 0) tone_off(r0_theremin); r0_theremin = -1; }

// =================================================================== 1 TAPE
typedef struct { u16 a, b; u8 rev; } Seg;
typedef struct { u8 init; u8 nseg; u8 speed; u8 sel; u8 cuts; u8 revd; u8 sped; Seg seg[10]; } S1;
static int r1_v = -1, r1_cur, r1_left, r1_len_frames, r1_angle, r1_elapsed;

void r01_enter(u8 *s)
{
    S1 *st = (S1 *)s;
    if (st->init != 2) {
        memset(st, 0, sizeof(*st));
        st->init = 1;
        st->nseg = 1;
        st->speed = 4;   // index into speeds
        st->sel = 255;
        st->seg[0].a = 0;
        st->seg[0].b = S_tape.len;
    }
    gfx_load(BOT, &img_bot_01);
    r1_v = -1; r1_cur = 0; r1_left = 0;
}

static const int SPEEDS[9] = { 50, 63, 75, 88, 100, 125, 150, 175, 200 };

static void r1_tick(S1 *st)
{
    if (r1_left > 0) { r1_left--; r1_elapsed++; return; }
    if (st->nseg == 0) return;
    r1_cur = (r1_cur + 1) % st->nseg;
    if (r1_left == 0 && r1_v < 0) r1_cur = 0;
    Seg *g = &st->seg[r1_cur];
    int rate = S_tape.rate * SPEEDS[st->speed] / 100;
    int len = (g->b - g->a) & ~3;
    const s8 *src = g->rev ? tape_rev + (S_tape.len - g->b) : S_tape.data + g->a;
    src = (const s8 *)((u32)src & ~3);
    r1_v = pcm(src, len, rate, 110, 64, false, 2);
    r1_len_frames = len * 60 / rate;
    r1_left = r1_len_frames;
    r1_elapsed = 0;
}

static int r1_strip_x(int pos) { return 16 + pos * 224 / S_tape.len; }

void r01_frame(u8 *s, u8 *chk)
{
    S1 *st = (S1 *)s;
    u8 dk = C(0x2b2a28), gr = C(0x7a756d), tan = C(0xc9b99a), cream = C(0xf2ecdf);
    r1_tick(st);
    r1_angle += SPEEDS[st->speed] / 25;
    // reels
    for (int k = 0; k < 2; k++) {
        int cx = k ? 188 : 68, cy = 68;
        gfx_restore_rect(BOT, cx - 38, cy - 38, 76, 76);
        gfx_disc(BOT, cx, cy, 36, dk);
        gfx_disc(BOT, cx, cy, 28, tan);
        int a = (r1_angle + k * 7) % 64;
        static const s8 cs[16] = { 0, 10, 18, 24, 26, 24, 18, 10, 0, -10, -18, -24, -26, -24, -18, -10 };
        int i = (a / 4) & 15, j = (i + 4) & 15;
        gfx_thick_line(BOT, cx - cs[(i + 4) & 15], cy - cs[i], cx + cs[(i + 4) & 15], cy + cs[i], dk);
        gfx_thick_line(BOT, cx - cs[(j + 4) & 15], cy - cs[j], cx + cs[(j + 4) & 15], cy + cs[j], dk);
        gfx_disc(BOT, cx, cy, 7, gr);
    }
    // tape path + head
    gfx_line(BOT, 68, 104, 116, 120, dk); gfx_line(BOT, 140, 120, 188, 104, dk);
    gfx_rect(BOT, 116, 114, 24, 14, gr);
    // strip
    gfx_restore_rect(BOT, 12, 128, 232, 30);
    gfx_rect(BOT, 16, 136, 224, 18, tan);
    gfx_frame(BOT, 16, 136, 224, 18, dk);
    for (int i = 0; i < st->nseg; i++) {
        Seg *g = &st->seg[i];
        int x0 = r1_strip_x(g->a), x1 = r1_strip_x(g->b);
        gfx_rect(BOT, x0 + 2, 141, x1 - x0 - 4, 8, g->rev ? dk : gr);
        if (g->rev) gfx_text(BOT, x0 + 4, 141, "<", cream);
        if (i == st->sel) gfx_frame(BOT, x0 + 1, 138, x1 - x0 - 2, 14, cream);
        if (i > 0) gfx_rect(BOT, x0, 136, 1, 18, cream);
    }
    // playhead
    int ph = 0;
    if (st->nseg && r1_len_frames > 0) {
        Seg *g = &st->seg[r1_cur % st->nseg];
        int f = r1_elapsed * 256 / r1_len_frames;
        if (f > 255) f = 255;
        int pos = g->rev ? g->b - (g->b - g->a) * f / 256 : g->a + (g->b - g->a) * f / 256;
        ph = pos;
        int x = r1_strip_x(pos);
        gfx_rect(BOT, x - 3, 130, 7, 2, dk); gfx_rect(BOT, x - 2, 132, 5, 2, dk); gfx_rect(BOT, x - 1, 134, 3, 2, dk);
    }
    for (int i = 0; i < st->nseg; i++) {
        int x0 = r1_strip_x(st->seg[i].a), x1 = r1_strip_x(st->seg[i].b);
        if (tap_in(x0, 134, x1 - x0, 22)) st->sel = (st->sel == i) ? 255 : i;
    }
    // buttons
    char sp[12];
    sprintf(sp, "%d%%", SPEEDS[st->speed]);
    gfx_rect(BOT, 150, 0, 106, 20, dk);
    gfx_text(BOT, 200, 7, sp, tan);
    if (ui_button(12, 162, 52, 22, "CUT", dk, cream, false) || (kdown & KEY_A)) {
        int ci = r1_cur % (st->nseg ? st->nseg : 1);
        Seg *g = &st->seg[ci];
        int at = ph & ~3;
        if (st->nseg < 10 && at - g->a > 900 && g->b - at > 900) {
            memmove(&st->seg[ci + 1], &st->seg[ci], sizeof(Seg) * (st->nseg - ci));
            st->seg[ci].b = at;
            st->seg[ci + 1].a = at;
            st->nseg++;
            st->cuts++;
            drum(D_RIM, 70, 64);
        }
    }
    if (ui_button(72, 162, 52, 22, "REV", cream, dk, false) || (kdown & KEY_X)) {
        int i = st->sel != 255 ? st->sel : r1_cur % st->nseg;
        st->seg[i].rev ^= 1;
        st->revd = 1;
    }
    if ((ui_button(132, 162, 52, 22, "SPD-", cream, dk, false) || (kdown & KEY_LEFT)) && st->speed > 0) { st->speed--; st->sped = 1; }
    if ((ui_button(192, 162, 52, 22, "SPD+", cream, dk, false) || (kdown & KEY_RIGHT)) && st->speed < 8) { st->speed++; st->sped = 1; }
    if (st->cuts >= 3) chk[0] = 1;
    if (st->revd) chk[1] = 1;
    if (st->sped) chk[2] = 1;
}

void r01_play(u8 *s, int t)
{
    if (t == 0) { r1_v = -1; r1_cur = 0; r1_left = 0; }
    r1_tick((S1 *)s);
}
void r01_leave(void) {}

// =================================================================== 2 LISTENING
typedef struct { u8 init; u8 have[3]; u8 sel; u8 grandad[3]; } S2;
static int r2_rec = -1, r2_rec_t, r2_play = -1, r2_play_t;
static const char *R2N[3] = { "BIRDS", "GATE", "RAIN" };
static Sample *R2S[3];

void r02_enter(u8 *s)
{
    S2 *st = (S2 *)s;
    if (st->init != 2) { memset(st, 0, sizeof(*st)); st->init = 1; }
    R2S[0] = &S_birds; R2S[1] = &S_gate; R2S[2] = &S_rain;
    gfx_load(BOT, &img_bot_02);
    r2_rec = -1; r2_play = -1;
}

static void r2_fill_grandad(int i)
{
    Sample *sm = R2S[i];
    for (int k = 0; k < FIELD_LEN; k++) {
        int src = k * sm->rate / MIC_RATE;
        field_slot[i][k] = src < sm->len ? sm->data[src] : 0;
    }
    DC_FlushRange(field_slot[i], FIELD_LEN);
}

void r02_frame(u8 *s, u8 *chk)
{
    S2 *st = (S2 *)s;
    u8 bark = C(0x2e2a24), slate = C(0x56616b), moss = C(0x8aa070), sky = C(0xdfe7ea);
    // recording state
    if (r2_rec >= 0) {
        r2_rec_t++;
        if (!mic_busy() && r2_rec_t > 10) {
            if (mic_peak() < 6) { r2_fill_grandad(r2_rec); st->grandad[r2_rec] = 1; }
            else st->grandad[r2_rec] = 0;
            st->have[r2_rec] = 1;
            field_have[r2_rec] = true;
            r2_rec = -1;
        } else if (r2_rec_t > 150) { // mic never answered
            soundMicOff();
            r2_fill_grandad(r2_rec); st->grandad[r2_rec] = 1; st->have[r2_rec] = 1; field_have[r2_rec] = true; r2_rec = -1;
        }
    }
    if (r2_play >= 0) { if (++r2_play_t > FIELD_LEN * 60 / MIC_RATE) r2_play = -1; }
    // meter
    gfx_rect(BOT, 24, 56, 56, 36, bark);
    int lvl = 0;
    if (r2_rec >= 0) lvl = mic_level() * 2 + rndn(10);
    else if (r2_play >= 0) {
        int pos = r2_play_t * MIC_RATE / 60;
        if (pos < FIELD_LEN) { int a = field_slot[r2_play][pos]; lvl = (a < 0 ? -a : a) * 2; }
    }
    for (int b = 0; b < 6; b++) {
        int h = lvl * (6 - abs(b - 2)) / 6 / 4 + (b * 7 + frame) % 3;
        if (h > 30) h = 30;
        gfx_rect(BOT, 28 + b * 8, 88 - h, 6, h, moss);
    }
    // REC button
    gfx_disc(BOT, 52, 120, 14, bark);
    gfx_disc(BOT, 52, 120, 8, r2_rec >= 0 && (frame / 8) % 2 ? moss : sky);
    if ((tap_in(36, 104, 32, 32) || (kdown & KEY_A)) && r2_rec < 0) {
        audio_stop_all();
        r2_rec = st->sel; r2_rec_t = 0;
        if (!mic_start(field_slot[r2_rec], FIELD_LEN)) r2_rec_t = 140;
    }
    // map pins
    static const int PX[3] = { 112, 166, 224 }, PY[3] = { 84, 58, 34 };
    for (int i = 0; i < 3; i++) {
        gfx_rect(BOT, PX[i], PY[i], 10, 10, st->have[i] ? moss : bark);
        gfx_frame(BOT, PX[i], PY[i], 10, 10, bark);
        char n[2] = { '1' + i, 0 };
        gfx_text(BOT, PX[i] + 3, PY[i] + 2, n, sky);
    }
    // slots
    for (int i = 0; i < 3; i++) {
        int y = 116 + i * 22;
        bool sel = st->sel == i;
        gfx_rect(BOT, 100, y, 144, 18, sel ? bark : slate);
        if (sel) gfx_frame(BOT, 100, y, 144, 18, moss);
        char l[24];
        sprintf(l, "%d %s", i + 1, R2N[i]);
        gfx_text(BOT, 106, y + 6, l, sky);
        gfx_text(BOT, 200, y + 6, r2_rec == i ? "REC" : st->have[i] ? (st->grandad[i] ? "GRAN" : "MINE") : "- -", st->have[i] ? moss : sky);
        if (tap_in(100, y, 144, 18)) {
            st->sel = i;
            if (st->have[i] && r2_rec < 0) {
                audio_stop_all();
                pcm(field_slot[i], FIELD_LEN, MIC_RATE, 115, 64, false, 4);
                r2_play = i; r2_play_t = 0;
            }
        }
    }
    if (kdown & KEY_DOWN) st->sel = (st->sel + 1) % 3;
    if (kdown & KEY_UP) st->sel = (st->sel + 2) % 3;
    gfx_restore_rect(BOT, 140, 0, 116, 20);
    if (r2_rec >= 0) gfx_text(BOT, 150, 7, "RECORDING...", moss);
    for (int i = 0; i < 3; i++) if (st->have[i]) chk[i] = 1;
}

void r02_play(u8 *s, int t)
{
    if (t == 0) {
        static const int lens[3] = { FIELD_LEN, FIELD_LEN * 3 / 4, FIELD_LEN * 5 / 8 };
        for (int i = 0; i < 3; i++) pcm(field_slot[i], lens[i] & ~3, MIC_RATE - i * 400, 85, 24 + i * 40, true, 30);
    }
    (void)s;
}
void r02_leave(void) { if (mic_busy()) soundMicOff(); }

// =================================================================== 3 PATCH
typedef struct { u8 init; u8 knob[5]; u8 adsr[4]; u8 steps[8]; u8 cab[6][2]; u8 sweep; } S3;
enum { K_TUNE, K_WAVE, K_CUT, K_RES, K_VCA };
static const int JX[10] = { 24, 52, 84, 112, 144, 172, 204, 232, 16, 36 };
static const int JY[10] = { 108, 108, 108, 108, 108, 108, 108, 108, 166, 166 };
#define R3_OUT(j) ((j) == 1 || (j) == 3 || (j) == 5 || (j) == 8 || (j) == 9)
static int r3_pending = -1, r3_step, r3_lastcut, r3_v1 = -1, r3_v2 = -1;
static Clock r3_clk;

static bool r3_has(S3 *st, int a, int b)
{
    for (int i = 0; i < 6; i++)
        if ((st->cab[i][0] == a && st->cab[i][1] == b) || (st->cab[i][0] == b && st->cab[i][1] == a)) return true;
    return false;
}

void r03_enter(u8 *s)
{
    S3 *st = (S3 *)s;
    if (st->init != 2) {
        memset(st, 0, sizeof(*st));
        st->init = 2;
        st->knob[K_TUNE] = 7; st->knob[K_WAVE] = 0; st->knob[K_CUT] = 6; st->knob[K_RES] = 3; st->knob[K_VCA] = 12;
        st->adsr[0] = 1; st->adsr[1] = 6; st->adsr[2] = 8; st->adsr[3] = 5;
        static const u8 def[8] = { 0, 3, 5, 3, 7, 5, 3, 2 };
        memcpy(st->steps, def, 8);
        memset(st->cab, 255, sizeof(st->cab));
    }
    gfx_load(BOT, &img_bot_03);
    r3_pending = -1;
    clock_set(&r3_clk, 120);
    r3_lastcut = st->knob[K_CUT];
    drag_reset();
}

static void r3_tick(S3 *st, bool sound)
{
    if (!clock_tick(&r3_clk) || (r3_clk.step & 1)) return;
    r3_step = (r3_clk.step / 2) & 7;
    bool chain = r3_has(st, 1, 2) && r3_has(st, 3, 6);
    bool cv = r3_has(st, 8, 0), gate = r3_has(st, 9, 4);
    bool env = gate && r3_has(st, 5, 7);
    if (!chain || !sound) return;
    static const int waves[4] = { W_SAW, W_SQ, W_PULSE, W_TRI };
    int note = 45 + (st->knob[K_TUNE] - 7) + (cv ? SCALE_MINOR[st->steps[r3_step] % 16] : 0);
    int vol = st->knob[K_VCA] * 8;
    int w = waves[st->knob[K_WAVE] / 4];
    int bright = st->knob[K_CUT] / 2;
    int stepf = fps16(120) * 2;
    if (env) {
        r3_v1 = tone(w, bright, note, vol, 64, 3 + st->adsr[1] * 2, 2 + st->adsr[3] * 4);
        tone_env(r3_v1, st->adsr[0] * 2, 2 + st->adsr[1] * 2, st->adsr[2] * 8);
    } else {
        if (r3_v1 >= 0) tone_off(r3_v1);
        r3_v1 = tone(w, bright, note, vol, 64, stepf, 2);
    }
    if (st->knob[K_RES] > 6) {
        r3_v2 = tone(W_SINE, 0, note + 12 + (st->knob[K_CUT] > 10 ? 7 : 0), (st->knob[K_RES] - 6) * 6, 64, stepf - 2, 4);
    }
}

void r03_frame(u8 *s, u8 *chk)
{
    S3 *st = (S3 *)s;
    u8 brown = C(0x3b2a1e), org = C(0xc4572a), mus = C(0xd9a531), cream = C(0xf3ead2);
    r3_tick(st, true);
    // knobs
    static const int KX[5] = { 28, 52, 88, 112, 216 };
    for (int i = 0; i < 5; i++) {
        int v = st->knob[i];
        drag_val(10 + i, KX[i] - 12, 46, 24, 28, &v, 0, 15, 4);
        st->knob[i] = v;
        gfx_rect(BOT, KX[i] - 10, 50, 21, 21, cream);
        knob(KX[i], 60, 8, v, brown, cream);
    }
    gfx_restore_rect(BOT, 8, 70, 112, 10);
    gfx_text(BOT, 14, 72, st->knob[K_WAVE] < 4 ? "SAW" : st->knob[K_WAVE] < 8 ? "SQUARE" : st->knob[K_WAVE] < 12 ? "PULSE" : "TRI", brown);
    // ADSR sliders
    for (int i = 0; i < 4; i++) {
        int x = 138 + i * 12;
        int v = st->adsr[i];
        drag_val(20 + i, x - 6, 44, 14, 48, &v, 0, 15, 3);
        st->adsr[i] = v;
        gfx_rect(BOT, x - 5, 44, 12, 48, cream);
        gfx_rect(BOT, x, 48, 3, 40, brown);
        int cy = 84 - v * 36 / 15;
        gfx_rect(BOT, x - 4, cy, 11, 5, mus);
    }
    gfx_restore_rect(BOT, 132, 90, 56, 8);
    gfx_text(BOT, 136, 90, "A D S R", brown);
    // filter sweep detection
    bool chain = r3_has(st, 1, 2) && r3_has(st, 3, 6);
    if (chain && abs(st->knob[K_CUT] - r3_lastcut) >= 1) { st->sweep += abs(st->knob[K_CUT] - r3_lastcut); }
    r3_lastcut = st->knob[K_CUT];
    // jacks + cables
    gfx_rect(BOT, 8, 98, 240, 28, cream);
    gfx_rect(BOT, 6, 154, 40, 32, cream);
    for (int i = 0; i < 10; i++) {
        bool out = R3_OUT(i);
        gfx_disc(BOT, JX[i], JY[i], 5, brown);
        gfx_disc(BOT, JX[i], JY[i], 2, out ? mus : cream);
        if (i == r3_pending && (frame / 6) % 2) gfx_circle(BOT, JX[i], JY[i], 8, org);
        if (tap_in(JX[i] - 9, JY[i] - 10, 18, 22)) {
            if (r3_pending < 0) {
                bool removed = false;
                for (int c = 0; c < 6; c++)
                    if (st->cab[c][0] == i || st->cab[c][1] == i) { st->cab[c][0] = st->cab[c][1] = 255; removed = true; }
                if (!removed) r3_pending = i;
            } else if (r3_pending == i) r3_pending = -1;
            else {
                int a = r3_pending, b = i;
                if (R3_OUT(a) != R3_OUT(b)) {
                    for (int c = 0; c < 6; c++)
                        if (st->cab[c][0] == 255) { st->cab[c][0] = a; st->cab[c][1] = b; break; }
                    drum(D_RIM, 60, 64);
                }
                r3_pending = -1;
            }
        }
    }
    gfx_text(BOT, 12, 117, "CV", brown); gfx_text(BOT, 44, 117, "OUT", brown); gfx_text(BOT, 78, 117, "IN", brown);
    gfx_text(BOT, 104, 117, "OUT", brown); gfx_text(BOT, 136, 117, "GATE", brown); gfx_text(BOT, 164, 117, "OUT", brown);
    gfx_text(BOT, 198, 117, "IN", brown); gfx_text(BOT, 226, 117, "CV", brown);
    gfx_text(BOT, 10, 176, "CV", brown); gfx_text(BOT, 30, 176, "GT", brown);
    for (int c = 0; c < 6; c++)
        if (st->cab[c][0] != 255) {
            int a = st->cab[c][0], b = st->cab[c][1];
            if (JY[a] == JY[b]) gfx_curve(BOT, JX[a], JY[a], JX[b], JY[b], 16 + abs(a - b) * 2, c & 1 ? mus : org);
            else gfx_curve(BOT, JX[a], JY[a], JX[b], JY[b], 10, c & 1 ? mus : org);
        }
    // sequencer
    for (int i = 0; i < 8; i++) {
        int x = 56 + i * 26;
        int v = st->steps[i];
        drag_val(30 + i, x - 12, 150, 24, 30, &v, 0, 15, 4);
        st->steps[i] = v;
        gfx_rect(BOT, x - 10, 154, 21, 21, cream);
        knob(x, 164, 8, v, brown, cream);
        gfx_rect(BOT, x - 1, 139, 4, 4, i == r3_step ? org : brown);
    }
    if (chain) chk[0] = 1;
    if (r3_has(st, 8, 0) && r3_has(st, 9, 4) && r3_has(st, 5, 7)) chk[1] = 1;
    if (st->sweep >= 6 && chain) chk[2] = 1;
    gfx_restore_rect(BOT, 120, 0, 136, 20);
    const char *stt = !chain ? "NO SIGNAL: PATCH IT" : !r3_has(st, 8, 0) ? "DRONE: PATCH SEQ CV" : !r3_has(st, 9, 4) ? "PATCH SEQ GATE" : "SIGNAL FLOWING";
    gfx_text(BOT, 248 - gfx_text_w(stt), 7, stt, chain ? cream : org);
}

void r03_play(u8 *s, int t)
{
    if (t == 0) clock_set(&r3_clk, 120);
    r3_tick((S3 *)s, true);
}
void r03_leave(void) {}

// =================================================================== 4 SOUND SYSTEM
typedef struct { u8 init; u8 mute[4]; u8 echo[4]; u8 rev[4]; u8 fader[4]; u8 xf; u8 dropped[4]; u8 back; u8 xmoved; } S4;
static Clock r4_clk;
static int r4_deck = -1, r4_plat_ang, r4_last_y, r4_scr_cool;
static const int R4BPM = 76;
static const s8 BASS[16] = { 45, 0, 0, 45, 0, 0, 48, 0, 43, 0, 0, 43, 0, 0, 40, 0 };
static const s8 VOX[16] = { 69, 0, 0, 0, 72, 0, 0, 71, 0, 0, 0, 0, 67, 0, 0, 0 };

void r04_enter(u8 *s)
{
    S4 *st = (S4 *)s;
    if (st->init != 2) {
        memset(st, 0, sizeof(*st));
        st->init = 1;
        for (int i = 0; i < 4; i++) { st->fader[i] = 11; st->echo[i] = 2; st->rev[i] = 3; }
    }
    gfx_load(BOT, &img_bot_04);
    clock_set(&r4_clk, R4BPM);
    r4_deck = -1;
    drag_reset();
}

static void r4_hit(S4 *st, int ch, int wave, int bright, int note, int vol, int pan, int len)
{
    int xa = 15 - st->xf;
    vol = vol * st->fader[ch] / 15 * xa / 15;
    if (vol <= 0) return;
    int rel = 3 + st->rev[ch] * 3;
    if (wave < 0) drum(note, vol, pan);
    else tone(wave, bright, note, vol, pan, len, rel);
    int d = fps16(R4BPM) * 3;
    for (int k = 1; k <= 3 && st->echo[ch] > 0; k++) {
        int ev = vol * st->echo[ch] / 16;
        for (int j = 1; j < k; j++) ev = ev * st->echo[ch] / 18;
        if (ev < 6) break;
        if (wave < 0) sched_drum(d * k, note, ev, pan + (k & 1 ? 20 : -20));
        else sched_tone(d * k, wave, bright > 1 ? bright - k : 0, note, ev, pan + (k & 1 ? 24 : -24), len, rel);
    }
}

static void r4_tick(S4 *st)
{
    int stepf = fps16(R4BPM);
    int xb = st->xf;
    if (xb > 0 && r4_deck < 0) r4_deck = pcm(S_break.data, S_break.len, S_break.rate * R4BPM / 96, 1, 64, true, 10);
    if (r4_deck >= 0) tone_vol(r4_deck, xb * 7);
    if (!clock_tick(&r4_clk)) return;
    int s = r4_clk.step & 15;
    if (!st->mute[0]) {
        if (s == 8) { r4_hit(st, 0, -1, 0, D_KICK, 120, 64, 0); r4_hit(st, 0, -1, 0, D_RIM, 80, 64, 0); }
        if ((s & 3) == 2) r4_hit(st, 0, -1, 0, D_HAT, 50, 80, 0);
    }
    if (!st->mute[1] && BASS[s]) r4_hit(st, 1, W_SINE, 0, BASS[s], 120, 64, stepf * 2);
    if (!st->mute[2] && (s & 3) == 2) {
        static const int ch[3] = { 57, 60, 64 };
        for (int k = 0; k < 3; k++) r4_hit(st, 2, W_SQ, 3, ch[k] + ((r4_clk.step / 16) & 1 ? -2 : 0), 34, 40, 3);
    }
    if (!st->mute[3] && VOX[s] && ((r4_clk.step / 16) & 1)) r4_hit(st, 3, W_PULSE, 4, VOX[s], 60, 90, stepf * 2);
}

void r04_frame(u8 *s, u8 *chk)
{
    S4 *st = (S4 *)s;
    u8 blk = C(0x111111), red = C(0xc8312b), grn = C(0x2f8f4e), gold = C(0xe5b53a);
    r4_tick(st);
    static const char *L[4] = { "DRM", "BAS", "SKA", "VOX" };
    for (int i = 0; i < 4; i++) {
        int cx = 26 + i * 40;
        gfx_rect(BOT, cx - 18, 26, 36, 104, blk);
        gfx_text(BOT, cx - 9, 30, L[i], gold);
        int e = st->echo[i], r = st->rev[i], f = st->fader[i];
        drag_val(40 + i, cx - 10, 40, 20, 16, &e, 0, 15, 4);
        drag_val(50 + i, cx - 10, 57, 20, 15, &r, 0, 15, 4);
        st->echo[i] = e; st->rev[i] = r;
        knob(cx, 48, 6, e, gold, blk);
        knob(cx, 64, 6, r, grn, blk);
        if (tap_in(cx - 12, 74, 24, 14)) {
            st->mute[i] ^= 1;
            if (st->mute[i]) st->dropped[i] = 1;
            else if (st->dropped[i]) st->back = 1;
        }
        if (st->mute[i]) gfx_rect(BOT, cx - 10, 76, 20, 10, red);
        else gfx_frame(BOT, cx - 10, 76, 20, 10, gold);
        if (tdown && tx > cx - 14 && tx < cx + 14 && ty > 90 && ty < 128) drag_val(60 + i, cx - 14, 90, 28, 38, &f, 0, 15, 2);
        else drag_val(60 + i, cx - 14, 90, 28, 38, &f, 0, 15, 2);
        st->fader[i] = f;
        gfx_rect(BOT, cx - 1, 92, 3, 32, gold);
        int fy = 120 - f * 28 / 15;
        gfx_rect(BOT, cx - 8, fy, 16, 6, gold);
        gfx_rect(BOT, cx - 8, fy + 2, 16, 1, blk);
    }
    // spring tank wobble when echo/reverb is up
    gfx_restore_rect(BOT, 208, 28, 40, 28);
    int wob = (st->rev[2] + st->echo[2]) / 4;
    for (int k = 0; k < 8; k++) gfx_line(BOT, 212 + k * 4, 42 + ((k + frame / 4) & 1 ? -wob - 2 : wob + 2), 216 + k * 4, 42 + ((k + frame / 4) & 1 ? wob + 2 : -wob - 2), grn);
    // turntables
    r4_plat_ang++;
    for (int k = 0; k < 2; k++) {
        int cx = k ? 212 : 44;
        gfx_restore_rect(BOT, cx - 26, 134, 52, 52);
        gfx_circle(BOT, cx, 160, 24, gold);
        gfx_circle(BOT, cx, 160, 18, grn);
        gfx_disc(BOT, cx, 160, 6, k ? gold : red);
        int a = (r4_plat_ang * (k ? 3 : 2) / 2) % 32;
        static const s8 cs[8] = { 0, 7, 10, 7, 0, -7, -10, -7 };
        gfx_disc(BOT, cx + cs[(a / 4 + 2) & 7] * 2, 160 + cs[(a / 4) & 7] * 2, 2, gold);
    }
    if (r4_scr_cool > 0) r4_scr_cool--;
    if (held_in(20, 136, 48, 48)) {
        int dy = ty - r4_last_y;
        if (abs(dy) > 3 && r4_scr_cool == 0) {
            pcm(S_scratch.data, S_scratch.len, S_scratch.rate * (dy > 0 ? 3 : 2) / 2, 90, 64, false, 2);
            r4_scr_cool = 6;
        }
    }
    r4_last_y = ty;
    // crossfader
    gfx_restore_rect(BOT, 84, 140, 90, 40);
    gfx_text(BOT, 100, 142, "X-FADE", gold);
    gfx_rect(BOT, 88, 162, 80, 6, gold);
    if (held_in(84, 150, 90, 30)) {
        int v = (tx - 88) * 15 / 80;
        st->xf = v < 0 ? 0 : v > 15 ? 15 : v;
        if (st->xf >= 5) st->xmoved = 1;
    }
    if (kdown & KEY_RIGHT && st->xf < 15) { st->xf++; if (st->xf >= 5) st->xmoved = 1; }
    if (kdown & KEY_LEFT && st->xf > 0) st->xf--;
    int cx = 88 + st->xf * 64 / 15;
    gfx_rect(BOT, cx, 156, 16, 18, red);
    gfx_text(BOT, 92, 180, "RIDDIM", gold); gfx_text(BOT, 146, 180, "BREAK", gold);
    if (st->back) chk[0] = 1;
    if (st->echo[2] >= 7 && !st->mute[2]) chk[1] = 1;
    if (st->xmoved) chk[2] = 1;
}

void r04_play(u8 *s, int t)
{
    if (t == 0) { clock_set(&r4_clk, R4BPM); r4_deck = -1; }
    r4_tick((S4 *)s);
}
void r04_leave(void) { r4_deck = -1; }
