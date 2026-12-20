// Rooms 5-9: Rhythm Machines, MIDI, Sampler, Tracker, Generative
#include "rooms.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

// =================================================================== 5 RHYTHM MACHINES
typedef struct { u8 init; u8 inst; u8 bpm; u8 chip[3]; u16 pat[5]; } S5;
static Clock r5_clk;
static const int R5KIND[5] = { D_KICK, D_SNARE, D_HAT, D_OHAT, D_CLAP };
static const int CHORDS[4][3] = { { 60, 64, 67 }, { 57, 60, 64 }, { 53, 57, 60 }, { 55, 59, 62 } };
static int step_x(int i) { return 10 + i * 148 / 10; }

void r05_enter(u8 *s)
{
    S5 *st = (S5 *)s;
    if (!st->init) {
        memset(st, 0, sizeof(*st));
        st->init = 1;
        st->bpm = 112;
    }
    gfx_load(BOT, &img_bot_05);
    clock_set(&r5_clk, st->bpm);
}

static void r5_tick(S5 *st)
{
    r5_clk.bpm = st->bpm;
    if (!clock_tick(&r5_clk)) return;
    int s = r5_clk.step & 15, bar = (r5_clk.step / 16) & 3;
    for (int k = 0; k < 5; k++)
        if (st->pat[k] & (1 << s)) drum(R5KIND[k], k == 0 ? 127 : k == 1 ? 105 : 70, k >= 2 ? 84 : 64);
    const int *ch = CHORDS[bar];
    int f = fps16(st->bpm);
    if (st->chip[0]) tone(W_PULSE, 5, ch[s % 3] + 12, 45, 40, f - 1, 1);
    if (st->chip[1] && (s == 0 || s == 6 || s == 8 || s == 14)) tone(W_TRI, 3, ch[0] - 24, 110, 64, f * 2, 2);
    if (st->chip[2] && (s == 0 || s == 3 || s == 10)) tone(W_SQ, 4, ch[(s / 3) % 3] + 12 + (s == 10 ? 2 : 0), 50, 90, f * 2, 3);
}

void r05_frame(u8 *s, u8 *chk)
{
    S5 *st = (S5 *)s;
    u8 blk = C(0x121212), org = C(0xf08a2c), grn = C(0x6fe08a), cream = C(0xefe6d2);
    r5_tick(st);
    // tempo display
    gfx_rect(BOT, 12, 28, 80, 36, blk);
    gfx_text(BOT, 18, 34, "BPM", grn);
    char b[8];
    sprintf(b, "%d", st->bpm);
    gfx_text2(BOT, 40, 40, b, grn);
    gfx_text(BOT, 18, 54, "-", grn); gfx_text(BOT, 84, 54, "+", grn);
    if (tap_in(12, 28, 40, 36) && st->bpm > 70) st->bpm -= 4;
    if (tap_in(52, 28, 40, 36) && st->bpm < 160) st->bpm += 4;
    // instruments
    static const char *IN[5] = { "BD", "SD", "CH", "OH", "CP" };
    for (int k = 0; k < 5; k++) {
        int x = 104 + k * 30, w = k == 4 ? 24 : 26;
        bool sel = st->inst == k;
        gfx_rect(BOT, x, 32, w, 14, sel ? org : blk);
        gfx_text(BOT, x + 5, 36, IN[k], sel ? blk : cream);
        if (tap_in(x, 30, w, 18)) { st->inst = k; drum(R5KIND[k], 100, 64); }
    }
    if (kdown & KEY_UP) st->inst = (st->inst + 4) % 5;
    if (kdown & KEY_DOWN) st->inst = (st->inst + 1) % 5;
    // steps
    int cur = r5_clk.step & 15;
    for (int i = 0; i < 16; i++) {
        int x = step_x(i);
        bool on = st->pat[st->inst] & (1 << i);
        gfx_rect(BOT, x, 76, 12, 20, on ? org : blk);
        bool other = false;
        for (int k = 0; k < 5; k++) if (k != st->inst && (st->pat[k] & (1 << i))) other = true;
        if (other && !on) gfx_rect(BOT, x + 4, 92, 4, 2, grn);
        gfx_rect(BOT, x, 98, 12, 3, i == cur ? grn : cream);
        if (tap_in(x - 1, 72, 14, 28)) st->pat[st->inst] ^= 1 << i;
    }
    // chip lanes
    static const char *VN[3] = { "V1 ARP", "V2 BASS", "V3 LEAD" };
    for (int v = 0; v < 3; v++) {
        int y = 128 + v * 18;
        if (tap_in(14, y - 2, 230, 18)) st->chip[v] ^= 1;
        gfx_rect(BOT, 14, y - 2, 30, 14, st->chip[v] ? grn : blk);
        gfx_text(BOT, 16, y + 2, VN[v], st->chip[v] ? blk : grn);
    }
    gfx_rect(BOT, 12, 112, 232, 12, blk);
    gfx_text(BOT, 20, 115, st->chip[0] || st->chip[1] || st->chip[2] ? "3-VOICE CHIP: ON" : "3-VOICE CHIP: TAP A LANE", grn);
    if (st->pat[0] && st->pat[1]) chk[0] = 1;
    if (__builtin_popcount(st->pat[2] | st->pat[3]) >= 2) chk[1] = 1;
    if (st->chip[0]) chk[2] = 1;
}

void r05_play(u8 *s, int t) { if (t == 0) clock_set(&r5_clk, ((S5 *)s)->bpm); r5_tick((S5 *)s); }
void r05_leave(void) {}

// =================================================================== 6 MIDI
typedef struct { u8 init; u16 rows[12]; u8 loops; } S6;
static Clock r6_clk;
static int r6_loops;

void r06_enter(u8 *s)
{
    S6 *st = (S6 *)s;
    if (!st->init) { memset(st, 0, sizeof(*st)); st->init = 1; }
    gfx_load(BOT, &img_bot_06);
    clock_set(&r6_clk, 104);
    r6_loops = 0;
}

static int r6_count(S6 *st, int *distinct)
{
    int n = 0, d = 0;
    for (int r = 0; r < 12; r++) { int c = __builtin_popcount(st->rows[r]); n += c; if (c) d++; }
    if (distinct) *distinct = d;
    return n;
}

static void r6_tick(S6 *st)
{
    if (!clock_tick(&r6_clk)) return;
    int s = r6_clk.step & 15;
    if (s == 0 && r6_clk.step > 0) r6_loops++;
    int f = fps16(104);
    for (int r = 0; r < 12; r++) {
        if (!(st->rows[r] & (1 << s))) continue;
        if (s > 0 && (st->rows[r] & (1 << (s - 1)))) continue; // held
        int len = 1;
        while (s + len < 16 && (st->rows[r] & (1 << (s + len)))) len++;
        int note = 71 - r;
        int v = tone(W_EPIANO, 6, note, 95, 64, f * len - 1, 14);
        tone_env(v, 1, 16, 70);
        tone(W_SINE, 0, note + 12, 18, 64, f * len - 1, 10);
    }
    if (s == 0) tone(W_ORGAN, 2, 48, 30, 64, f * 15, 20);
    if ((s & 3) == 0) drum(s == 0 || s == 8 ? D_KICK : D_SNARE, 60, 64);
    if ((s & 1) == 0) drum(D_HAT, 25, 80);
}

void r06_frame(u8 *s, u8 *chk)
{
    S6 *st = (S6 *)s;
    u8 navy = C(0x141a3d), blue = C(0x2f6bff), pink = C(0xff4fa3), white = C(0xf7f5ff);
    r6_tick(st);
    int cur = r6_clk.step & 15;
    // grid
    gfx_rect(BOT, 0, 20, 256, 172, navy);
    for (int r = 0; r < 12; r++) {
        int y = 20 + r * 14;
        int pc = (71 - r) % 12;
        bool blackkey = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
        gfx_rect(BOT, 0, y, 32, 13, white);
        if (blackkey) gfx_rect(BOT, 0, y + 2, 20, 9, navy);
        gfx_rect(BOT, 0, y + 13, 32, 1, navy);
        if (pc == 0) gfx_text(BOT, 22, y + 4, "C", navy);
        gfx_rect(BOT, 32, y + 13, 224, 1, blue);
        if (blackkey) gfx_rect(BOT, 32, y, 224, 13, C(0x18204a));
    }
    for (int c = 0; c <= 16; c++) gfx_rect(BOT, 32 + c * 14, 20, 1, 172, (c & 3) == 0 ? blue : C(0x222a5a));
    for (int r = 0; r < 12; r++)
        for (int c = 0; c < 16; c++)
            if (st->rows[r] & (1 << c)) {
                bool joinl = c > 0 && (st->rows[r] & (1 << (c - 1)));
                gfx_rect(BOT, 32 + c * 14 + (joinl ? 0 : 2), 20 + r * 14 + 3, joinl ? 14 : 12, 8, pink);
            }
    gfx_rect(BOT, 32 + cur * 14 + 7, 20, 1, 172, white);
    for (int r = 0; r < 12; r++)
        for (int c = 0; c < 16; c++)
            if (tap_in(32 + c * 14, 20 + r * 14, 14, 14)) {
                st->rows[r] ^= 1 << c;
                if (st->rows[r] & (1 << c)) { int v = tone(W_EPIANO, 6, 71 - r, 90, 64, 8, 12); tone_env(v, 1, 10, 60); }
            }
    // keyboard preview
    for (int r = 0; r < 12; r++) if (tap_in(0, 20 + r * 14, 32, 14)) { int v = tone(W_EPIANO, 6, 71 - r, 90, 64, 10, 12); tone_env(v, 1, 10, 60); }
    int d;
    int n = r6_count(st, &d);
    if (n >= 8) chk[0] = 1;
    if (d >= 4) chk[1] = 1;
    if (chk[0] && r6_loops >= 2) chk[2] = 1;
    if (!chk[0]) r6_loops = 0;
    gfx_restore_rect(BOT, 130, 0, 126, 20);
    char b[24];
    sprintf(b, "%d NOTES", n);
    gfx_text(BOT, 248 - gfx_text_w(b), 7, b, white);
}

void r06_play(u8 *s, int t) { if (t == 0) clock_set(&r6_clk, 104); r6_tick((S6 *)s); }
void r06_leave(void) {}

// =================================================================== 7 SAMPLER
typedef struct { u8 init; u8 src; u8 chopi; u8 swing; u8 pitch; u8 rec; u8 seq; u8 pat[16]; u8 hits; u8 chopped; } S7;
static Clock r7_clk;
static int r7_lit[16], r7_pend_step = -1, r7_pend_slice, r7_pend_delay;
static const int CHOPS[3] = { 4, 8, 16 };

static void r7_source(S7 *st, const s8 **d, int *len, int *rate)
{
    if (st->src == 1) { *d = S_tape.data; *len = S_tape.len; *rate = S_tape.rate; return; }
    if (st->src == 2) { int i = field_have[2] ? 2 : field_have[0] ? 0 : 1; *d = field_slot[i]; *len = FIELD_LEN; *rate = MIC_RATE; return; }
    *d = S_break.data; *len = S_break.len; *rate = S_break.rate;
}

static void r7_hit(S7 *st, int i)
{
    const s8 *d; int len, rate;
    r7_source(st, &d, &len, &rate);
    int n = CHOPS[st->chopi];
    int sl = (len / n) & ~3;
    int k = i % n;
    rate = rate * (8 + st->pitch) / 15;
    pcm(d + k * sl, sl, rate, 120, 64, false, 2);
    r7_lit[i] = 8;
}

void r07_enter(u8 *s)
{
    S7 *st = (S7 *)s;
    if (!st->init) { memset(st, 0, sizeof(*st)); st->init = 1; st->pitch = 7; st->swing = 3; }
    gfx_load(BOT, &img_bot_07);
    clock_set(&r7_clk, 92);
    drag_reset();
}

static void r7_tick(S7 *st, bool on)
{
    if (r7_pend_step >= 0 && --r7_pend_delay <= 0) { r7_hit(st, r7_pend_slice); r7_pend_step = -1; }
    if (!clock_tick(&r7_clk) || !on) return;
    int s = r7_clk.step & 15;
    if (st->pat[s]) {
        if (s & 1) { r7_pend_step = s; r7_pend_slice = st->pat[s] - 1; r7_pend_delay = st->swing * fps16(92) / 20 + 1; }
        else r7_hit(st, st->pat[s] - 1);
    }
}

void r07_frame(u8 *s, u8 *chk)
{
    S7 *st = (S7 *)s;
    u8 ch = C(0x2c2b29), pad = C(0x8b8780), red = C(0xe0342c), grey = C(0xc9c4bb);
    r7_tick(st, st->seq);
    // pads
    for (int i = 0; i < 16; i++) {
        int x = 12 + (i % 4) * 26, y = 32 + (i / 4) * 26;
        bool active = i < CHOPS[st->chopi];
        if (r7_lit[i] > 0) r7_lit[i]--;
        gfx_rect(BOT, x, y, 22, 22, r7_lit[i] ? red : active ? pad : grey);
        gfx_frame(BOT, x, y, 22, 22, ch);
        if (tap_in(x, y, 22, 22) && active) {
            r7_hit(st, i);
            if (st->hits < 255) st->hits++;
            if (st->rec && st->seq) {
                int q = ((r7_clk.step & 15) + (r7_clk.acc > 1800 ? 1 : 0)) & 15;
                st->pat[q] = i + 1;
            }
        }
    }
    // LCD waveform
    const s8 *d; int len, rate;
    r7_source(st, &d, &len, &rate);
    gfx_rect(BOT, 124, 32, 120, 72, ch);
    for (int x = 0; x < 116; x++) {
        int a = 0;
        int i0 = x * len / 116, i1 = (x + 1) * len / 116;
        for (int i = i0; i < i1; i += 8) { int v = d[i]; if (v < 0) v = -v; if (v > a) a = v; }
        int h = a * 30 / 128;
        gfx_rect(BOT, 126 + x, 68 - h, 1, h * 2 + 1, grey);
    }
    int n = CHOPS[st->chopi];
    for (int k = 1; k < n; k++) gfx_rect(BOT, 126 + k * 116 / n, 34, 1, 68, red);
    if (tap_in(124, 32, 120, 72)) st->src = (st->src + 1) % 3;
    static const char *SN[3] = { "BREAK", "GRANDAD'S TAPE", "YOUR FIELD SOUND" };
    gfx_rect(BOT, 124, 112, 120, 20, ch);
    char b[32];
    sprintf(b, "CHOP %d / 16", n);
    gfx_text(BOT, 130, 119, b, grey);
    { u8 bgc = gfx_base_px(BOT, 2, 190); gfx_rect(BOT, 120, 166, 136, 22, bgc); }
    gfx_text(BOT, 126, 170, SN[st->src], ch);
    gfx_text(BOT, 126, 178, "TAP SCREEN: SOURCE", pad);
    if (ui_button(124, 144, 36, 18, "REC", pad, ch, st->rec)) st->rec ^= 1;
    if (ui_button(166, 144, 36, 18, "CHOP", pad, ch, false)) { st->chopi = (st->chopi + 1) % 3; st->chopped = 1; }
    if (ui_button(208, 144, 36, 18, "SEQ", ch, grey, st->seq)) { st->seq ^= 1; clock_set(&r7_clk, 92); }
    if (st->rec && (frame / 10) % 2) gfx_disc(BOT, 232, 8, 3, red);
    // knobs
    int sw = st->swing, pi = st->pitch;
    drag_val(70, 14, 142, 28, 28, &sw, 0, 15, 4);
    drag_val(71, 66, 142, 28, 28, &pi, 0, 15, 4);
    st->swing = sw; st->pitch = pi;
    { u8 bgc = gfx_base_px(BOT, 2, 190); gfx_rect(BOT, 4, 140, 112, 48, bgc); }
    knob(28, 156, 10, sw, ch, grey);
    knob(80, 156, 10, pi, ch, grey);
    sprintf(b, "SWING %d", sw * 4 + 50);
    gfx_text(BOT, 8, 176, b, ch);
    gfx_text(BOT, 66, 176, "PITCH", ch);
    // pattern display
    int ph = 0;
    for (int i = 0; i < 16; i++) if (st->pat[i]) ph++;
    for (int i = 0; i < 16; i++) gfx_rect(BOT, 12 + i * 6, 136, 5, 3, st->pat[i] ? red : (st->seq && (r7_clk.step & 15) == i ? ch : pad));
    if (st->hits >= 8) chk[0] = 1;
    if (st->chopped) chk[1] = 1;
    if (ph >= 4) chk[2] = 1;
    if (kdown & KEY_B) memset(st->pat, 0, 16);
}

void r07_play(u8 *s, int t) { if (t == 0) clock_set(&r7_clk, 92); r7_tick((S7 *)s, true); }
void r07_leave(void) {}

// =================================================================== 8 TRACKER
typedef struct { u8 init; u8 cell[16][3]; u8 last[3]; u8 played; } S8;
static Clock r8_clk;
static int r8_row, r8_ch, r8_play, r8_prow = -1, r8_rows_played;
static const char *NN[12] = { "C-", "C#", "D-", "D#", "E-", "F-", "F#", "G-", "G#", "A-", "A#", "B-" };

void r08_enter(u8 *s)
{
    S8 *st = (S8 *)s;
    if (!st->init) {
        memset(st, 0, sizeof(*st));
        st->init = 1;
        st->last[0] = 1; st->last[1] = 36; st->last[2] = 60;
    }
    gfx_load(BOT, &img_bot_08);
    r8_row = 0; r8_ch = 0; r8_play = 0; r8_prow = -1;
    clock_set(&r8_clk, 125);
}

static void r8_trigger(S8 *st, int row)
{
    int f = fps16(125);
    u8 a = st->cell[row][0], b = st->cell[row][1], c = st->cell[row][2];
    if (a) drum(a == 1 ? D_KICK : a == 2 ? D_SNARE : a == 3 ? D_HAT : D_OHAT, 115, 64);
    if (b) tone(W_SQ, 2, b, 100, 50, f * 2, 3);
    if (c) { int v = tone(W_SAW, 4, c, 65, 80, f * 2, 6); tone_env(v, 0, 6, 80); }
}

static void r8_tick(S8 *st, bool on)
{
    if (!clock_tick(&r8_clk) || !on) return;
    r8_prow = r8_clk.step & 15;
    r8_trigger(st, r8_prow);
    r8_rows_played++;
}

static void cellname(char *b, int ch, u8 v)
{
    if (!v) { strcpy(b, "--- --"); return; }
    if (ch == 0) { static const char *D[4] = { "BD", "SD", "HH", "OH" }; sprintf(b, "%s  0%d", D[(v - 1) & 3], v); return; }
    sprintf(b, "%s%d 0%d", NN[v % 12], v / 12 - 1, ch + 1);
}

void r08_frame(u8 *s, u8 *chk)
{
    S8 *st = (S8 *)s;
    u8 navy = C(0x0b1a4a), cyan = C(0x19c3d6), mag = C(0xd43a9a), white = C(0xf4f4f4);
    r8_tick(st, r8_play);
    // input
    if (kdown & KEY_UP) r8_row = (r8_row + 15) & 15;
    if (kdown & KEY_DOWN) r8_row = (r8_row + 1) & 15;
    if (kdown & KEY_LEFT) r8_ch = (r8_ch + 2) % 3;
    if (kdown & KEY_RIGHT) r8_ch = (r8_ch + 1) % 3;
    u8 *cell = &st->cell[r8_row][r8_ch];
    if (kdown & KEY_A) { if (!*cell) *cell = st->last[r8_ch]; r8_trigger(st, r8_row); if (!r8_play) r8_row = (r8_row + 1) & 15; }
    if (kdown & KEY_B) *cell = 0;
    if (kdown & (KEY_X | KEY_Y)) {
        if (*cell) {
            int d = (kdown & KEY_X) ? 1 : -1;
            if (r8_ch == 0) *cell = ((*cell - 1 + d + 4) % 4) + 1;
            else { int v = *cell + d; if (v < 24) v = 24; if (v > 96) v = 96; *cell = v; }
            st->last[r8_ch] = *cell;
            r8_trigger(st, r8_row);
        }
    }
    if (kdown & KEY_START || tap_in(0, 0, 256, 20)) { r8_play = !r8_play; clock_set(&r8_clk, 125); r8_rows_played = 0; }
    int view = r8_play && r8_prow >= 0 ? r8_prow : r8_row;
    // draw
    gfx_rect(BOT, 0, 0, 256, 20, cyan);
    gfx_text(BOT, 8, 7, r8_play ? "PATTERN 00  PLAYING" : "PATTERN 00  STOPPED", navy);
    gfx_text(BOT, 168, 7, "BPM 125", navy);
    gfx_rect(BOT, 0, 20, 256, 172, navy);
    gfx_text(BOT, 8, 26, "RW", cyan); gfx_text(BOT, 40, 26, "CH1 DRUM", cyan); gfx_text(BOT, 114, 26, "CH2 BASS", cyan); gfx_text(BOT, 188, 26, "CH3 LEAD", cyan);
    gfx_rect(BOT, 32, 24, 1, 168, C(0x123a7a)); gfx_rect(BOT, 106, 24, 1, 168, C(0x123a7a)); gfx_rect(BOT, 180, 24, 1, 168, C(0x123a7a));
    for (int k = 0; k < 9; k++) {
        int row = view - 4 + k;
        if (row < 0 || row > 15) continue;
        int y = 40 + k * 16;
        bool mid = k == 4;
        if (mid) gfx_rect(BOT, 0, y, 256, 16, mag);
        char b[16];
        sprintf(b, "%02X", row);
        gfx_text(BOT, 8, y + 5, b, mid ? white : cyan);
        for (int c = 0; c < 3; c++) {
            cellname(b, c, st->cell[row][c]);
            int x = 40 + c * 74;
            gfx_text(BOT, x, y + 5, b, st->cell[row][c] ? white : C(0x5a6aa0));
            if (row == r8_row && c == r8_ch && !r8_play) gfx_frame(BOT, x - 3, y + 1, 70, 14, (frame / 10) % 2 ? white : cyan);
            if (tap_in(x - 4, y, 74, 16)) {
                if (r8_row == row && r8_ch == c) {
                    u8 *ce = &st->cell[row][c];
                    if (!*ce) *ce = st->last[c];
                    else if (c == 0) *ce = (*ce % 4) + 1;
                    else { *ce = *ce + 1; if (*ce > 84) *ce = 24; }
                    st->last[c] = *ce;
                    r8_trigger(st, row);
                }
                r8_row = row; r8_ch = c;
            }
        }
    }
    int n = 0, used[3] = { 0, 0, 0 };
    for (int r = 0; r < 16; r++) for (int c = 0; c < 3; c++) if (st->cell[r][c]) { n++; used[c] = 1; }
    if (n >= 8) chk[0] = 1;
    if (used[0] && used[1] && used[2]) chk[1] = 1;
    if (r8_play && r8_rows_played >= 16 && n > 0) { chk[2] = 1; st->played = 1; }
}

void r08_play(u8 *s, int t) { if (t == 0) clock_set(&r8_clk, 125); r8_tick((S8 *)s, true); }
void r08_leave(void) {}

// =================================================================== 9 GENERATIVE
typedef struct { u8 init; u8 chance, drift, density, set; u8 moved_c, moved_d; u16 seconds; } S9;
static Clock r9_clk;
static int r9_deg[3], r9_drone = -1, r9_drone2 = -1, r9_listen, r9_flash[3];
static const int LOOPSETS[3][3] = { { 3, 7, 11 }, { 4, 5, 9 }, { 5, 8, 13 } };

void r09_enter(u8 *s)
{
    S9 *st = (S9 *)s;
    if (!st->init) { memset(st, 0, sizeof(*st)); st->init = 1; st->chance = 9; st->drift = 4; st->density = 5; }
    gfx_load(BOT, &img_bot_09);
    clock_set(&r9_clk, 84);
    r9_deg[0] = 4; r9_deg[1] = 2; r9_deg[2] = 7;
    r9_drone = -1; r9_listen = 0;
    drag_reset();
}

static void r9_tick(S9 *st)
{
    if (!tone_alive(r9_drone)) { r9_drone = tone(W_SINE, 0, 45, 45, 50, -1, 60); tone_env(r9_drone, 90, 0, 127); }
    if (!tone_alive(r9_drone2)) { r9_drone2 = tone(W_TRI, 1, 52, 25, 78, -1, 60); tone_env(r9_drone2, 120, 0, 127); }
    if (!clock_tick(&r9_clk) || (r9_clk.step & 1)) return;
    int e = r9_clk.step / 2; // eighth notes
    const int *L = LOOPSETS[st->set % 3];
    int f = fps16(84) * 2;
    for (int i = 0; i < 3; i++) {
        if (e % L[i] != 0) continue;
        if (rndn(16) <= st->chance) {
            if (rndn(16) < st->drift) r9_deg[i] += rndn(3) - 1;
            if (r9_deg[i] < 0) r9_deg[i] = 1;
            if (r9_deg[i] > 11) r9_deg[i] = 10;
            int note = 57 + SCALE_PENTA[r9_deg[i]] + (i == 2 ? 12 : i == 0 ? -12 : 0);
            int w = i == 0 ? W_TRI : i == 1 ? W_SINE : W_EPIANO;
            int v = tone(w, 2, note, i == 0 ? 80 : 65, 30 + i * 34, f * L[i] / 2, 50);
            tone_env(v, 4, 40, 50);
            if (st->density > 6) sched_tone(f * 3 / 2, W_SINE, 0, note + 12, (st->density - 6) * 6, 100 - i * 30, f, 40);
            if (st->density > 10) sched_tone(f * 3, W_SINE, 0, note + 7, (st->density - 9) * 4, 40 + i * 20, f, 40);
            r9_flash[i] = 10;
        }
    }
    if (e % 32 == 0 && e > 0 && rndn(16) < st->drift + 2) {
        static const int roots[4] = { 45, 41, 43, 48 };
        int r = roots[rndn(4)];
        if (r9_drone >= 0) tone_note(r9_drone, r);
        if (r9_drone2 >= 0) tone_note(r9_drone2, r + 7);
    }
}

void r09_frame(u8 *s, u8 *chk)
{
    S9 *st = (S9 *)s;
    u8 ink = C(0x2a2440), blue = C(0x8d93c9), lav = C(0xc6b4e0), peach = C(0xf6d7c3);
    r9_tick(st);
    r9_listen++;
    // rings
    gfx_restore_rect(BOT, 0, 20, 164, 172);
    gfx_rect(BOT, 0, 20, 164, 172, ink);
    const int *L = LOOPSETS[st->set % 3];
    static const int RR[3] = { 60, 40, 20 };
    u8 rc[3] = { blue, lav, peach };
    int pos16 = r9_clk.step * 3600 + r9_clk.acc * 4 / 4;
    for (int i = 0; i < 3; i++) {
        gfx_circle(BOT, 84, 104, RR[i], rc[i]);
        // phase within loop (in eighths)
        long long period = (long long)L[i] * 2 * 3600;
        long long ph = ((long long)r9_clk.step * 3600 + r9_clk.acc) % period;
        int ang = (int)(ph * 32768 / period);
        int dx = (sinLerp(ang) * RR[i]) >> 12, dy = -(cosLerp(ang) * RR[i]) >> 12;
        int sz = r9_flash[i] > 0 ? 6 : 4;
        if (r9_flash[i] > 0) r9_flash[i]--;
        gfx_rect(BOT, 84 + dx - sz / 2, 104 + dy - sz / 2, sz, sz, r9_flash[i] ? peach : rc[i]);
    }
    (void)pos16;
    gfx_rect(BOT, 82, 102, 5, 5, peach);
    // sliders
    gfx_restore_rect(BOT, 164, 20, 92, 172);
    gfx_rect(BOT, 164, 20, 92, 172, ink);
    static const char *SN[3] = { "CHANCE", "DRIFT", "DENSITY" };
    u8 *vals[3] = { &st->chance, &st->drift, &st->density };
    for (int k = 0; k < 3; k++) {
        int y = 50 + k * 36;
        gfx_text(BOT, 168, y - 12, SN[k], lav);
        gfx_rect(BOT, 168, y, 76, 6, blue);
        if (held_in(164, y - 10, 92, 26)) {
            int v = (tx - 168) * 15 / 76;
            v = v < 0 ? 0 : v > 15 ? 15 : v;
            if (v != *vals[k]) { *vals[k] = v; if (k == 0) st->moved_c = 1; if (k == 1) st->moved_d = 1; }
        }
        int w = *vals[k] * 76 / 15;
        gfx_rect(BOT, 168, y, w, 6, peach);
        gfx_rect(BOT, 166 + w, y - 4, 6, 14, lav);
    }
    gfx_text(BOT, 168, 152, "LOOPS", lav);
    char b[24];
    sprintf(b, "%d . %d . %d", L[0], L[1], L[2]);
    gfx_text(BOT, 168, 166, b, peach);
    if (tap_in(164, 146, 92, 30)) st->set = (st->set + 1) % 3;
    int secs = r9_listen / 60;
    sprintf(b, "LISTENING %d:%02d", secs / 60, secs % 60);
    gfx_text(BOT, 8, 180, b, lav);
    if (st->moved_c) chk[0] = 1;
    if (st->moved_d) chk[1] = 1;
    if (r9_listen >= 30 * 60) chk[2] = 1;
}

void r09_play(u8 *s, int t) { if (t == 0) { clock_set(&r9_clk, 84); r9_drone = r9_drone2 = -1; } r9_tick((S9 *)s); }
void r09_leave(void) { if (r9_drone >= 0) tone_off(r9_drone); if (r9_drone2 >= 0) tone_off(r9_drone2); r9_drone = r9_drone2 = -1; }
