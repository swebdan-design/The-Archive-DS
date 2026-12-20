// Rooms 10-13: Studio, Software, Touch, The Lab
#include "rooms.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

// =================================================================== 10 STUDIO
typedef struct { u8 init; u8 fader[6]; u8 ins[6]; u8 mute[4]; u8 moved; u8 bars; u8 done; } S10;
static Clock r10_clk;
static int r10_meter[6], r10_vox = -1, r10_tape = -1;
static const s8 R10BASS[16] = { 45, 0, 0, 45, 0, 0, 0, 0, 41, 0, 0, 41, 0, 43, 0, 0 };
static const s8 R10VOX[32] = { 69, 0, 0, 0, 72, 0, 71, 0, 69, 0, 0, 0, 67, 0, 0, 0, 65, 0, 0, 0, 69, 0, 67, 0, 64, 0, 0, 0, 0, 0, 0, 0 };

void r10_enter(u8 *s)
{
    S10 *st = (S10 *)s;
    if (!st->init) {
        memset(st, 0, sizeof(*st));
        st->init = 1;
        static const u8 f[6] = { 15, 4, 13, 3, 14, 12 };
        memcpy(st->fader, f, 6);
    }
    gfx_load(BOT, &img_bot_10);
    clock_set(&r10_clk, 100);
    r10_tape = -1;
    drag_reset();
}

static int r10_v(S10 *st, int ch, int base)
{
    int v = base * st->fader[ch] / 15 * st->fader[5] / 15;
    if (st->ins[ch] & 2) v = v < 40 ? v + 25 : v + 8;   // COMP: lifts quiet parts
    return v > 127 ? 127 : v;
}

static void r10_tick(S10 *st)
{
    if (!clock_tick(&r10_clk)) return;
    int s = r10_clk.step & 15, bar = (r10_clk.step / 16) & 7;
    if (s == 0 && r10_clk.step > 0 && bar == 0) st->bars = 8;
    int clip = bar / 2, f = fps16(100);
    // T1 drums (Room 5 pattern if you made one)
    if (!st->mute[0] || clip != 1) {
        u16 k = 0x0101, sn = 0x1010, h = 0x5555;
        if (save.done & (1 << 5)) { u16 *p = (u16 *)(save.room[5] + 6); if (p[0] | p[1]) { k = p[0]; sn = p[1]; h = p[2] | p[3]; } }
        int v = r10_v(st, 0, 120);
        if (k & (1 << s)) { drum(D_KICK, v, 64); r10_meter[0] = v; }
        if (sn & (1 << s)) drum(D_SNARE, v * 4 / 5, 64);
        if (h & (1 << s)) drum(D_HAT, v / 2, 84);
    }
    // T2 bass
    if (R10BASS[s] && !(st->mute[1] && clip == 2)) {
        int v = r10_v(st, 1, 115);
        tone(W_SQ, st->ins[1] & 1 ? 5 : 1, R10BASS[s] - 12, v, 64, f * 2, 3);
        r10_meter[1] = v;
    }
    // T3 keys (chords on the bar)
    if (s == 0 || s == 10) {
        static const int prog[4][3] = { { 57, 60, 64 }, { 53, 57, 60 }, { 55, 59, 62 }, { 52, 55, 59 } };
        int v = r10_v(st, 2, 50);
        if (!(st->mute[2] && clip == 3))
            for (int i = 0; i < 3; i++) { int x = tone(W_EPIANO, st->ins[2] & 1 ? 7 : 4, prog[(bar / 2) & 3][i], v, 40 + i * 24, f * 6, 18); tone_env(x, 1, 30, 60); }
        r10_meter[2] = v;
    }
    // T4 tape loop texture
    if (s == 0 && (bar & 1) == 0 && !(st->mute[3] && clip == 0)) {
        int v = r10_v(st, 3, 90);
        r10_tape = pcm(S_tape.data, S_tape.len, S_tape.rate, v, 30, false, 10);
        r10_meter[3] = v;
    }
    // T5 vox: TUNE insert snaps pitch, without it the voice drifts
    int n = R10VOX[(r10_clk.step) & 31];
    if (n) {
        int v = r10_v(st, 4, 80);
        r10_vox = tone((st->ins[4] & 2) ? W_SQ : W_PULSE, st->ins[4] & 1 ? 6 : 3, n, v, 90, f * 3, 6);
        r10_meter[4] = v;
    } else if (r10_vox >= 0 && !(st->ins[4] & 2)) {
        int hz = midi_hz(R10VOX[(r10_clk.step - 1) & 31] ? R10VOX[(r10_clk.step - 1) & 31] : 69);
        tone_hz(r10_vox, hz - 6 + rndn(5));
    }
    r10_meter[5] = st->fader[5] * 8;
}

void r10_frame(u8 *s, u8 *chk)
{
    S10 *st = (S10 *)s;
    u8 ch = C(0x26282a), teal = C(0x2a9d8f), amber = C(0xf2a93b), beige = C(0xd8cfbd);
    r10_tick(st);
    // timeline: 4 lanes, 4 clips each
    gfx_rect(BOT, 0, 20, 256, 86, ch);
    static const char *LN[4] = { "DRUMS", "BASS", "KEYS", "TAPE" };
    for (int l = 0; l < 4; l++) {
        int y = 32 + l * 18;
        gfx_text(BOT, 2, y + 5, LN[l], beige);
        for (int c = 0; c < 4; c++) {
            int x = 36 + c * 54;
            bool muted = st->mute[l] && ((l == 0 && c == 1) || (l == 1 && c == 2) || (l == 2 && c == 3) || (l == 3 && c == 0));
            u8 col = l == 1 ? beige : teal;
            if (muted) gfx_frame(BOT, x, y, 52, 16, C(0x55575a));
            else {
                gfx_frame(BOT, x, y, 52, 16, col);
                for (int k = 0; k < 24; k++) {
                    int h = ((k * 7 + l * 5 + c * 3) % 6) + 1;
                    gfx_rect(BOT, x + 2 + k * 2, y + 8 - h, 1, h * 2, col);
                }
            }
            if (tap_in(x, y, 52, 16)) {
                bool owns = (l == 0 && c == 1) || (l == 1 && c == 2) || (l == 2 && c == 3) || (l == 3 && c == 0);
                if (owns) st->mute[l] ^= 1;
            }
        }
    }
    for (int c = 0; c <= 4; c++) gfx_rect(BOT, 36 + c * 54, 24, 1, 4, beige);
    int pos = (r10_clk.step & 127) * 216 / 128 + 36;
    gfx_rect(BOT, pos, 24, 1, 80, amber);
    // mixer
    gfx_restore_rect(BOT, 0, 106, 256, 86);
    static const char *TN[6] = { "T1", "T2", "T3", "T4", "T5", "MST" };
    for (int i = 0; i < 6; i++) {
        int x = 12 + i * 40, cx = 26 + i * 40;
        gfx_rect(BOT, x - 2, 118, 34, 72, ch);
        gfx_text(BOT, x, 120, TN[i], beige);
        if (i < 5) {
            gfx_rect(BOT, x, 130, 24, 6, (st->ins[i] & 1) ? amber : beige);
            gfx_text(BOT, x + 2, 130, "EQ", ch);
            gfx_rect(BOT, x, 138, 24, 6, (st->ins[i] & 2) ? amber : teal);
            gfx_text(BOT, x + 2, 138, i == 4 ? "TUNE" : "COMP", ch);
            if (tap_in(x, 128, 24, 9)) st->ins[i] ^= 1;
            if (tap_in(x, 137, 24, 9)) st->ins[i] ^= 2;
        }
        int f = st->fader[i], old = f;
        drag_val(80 + i, cx - 14, 148, 28, 42, &f, 0, 15, 2);
        st->fader[i] = f;
        if (f != old) st->moved |= 1 << i;
        gfx_rect(BOT, cx - 1, 150, 2, 36, beige);
        int fy = 182 - f * 30 / 15;
        gfx_rect(BOT, cx - 7, fy, 14, 6, beige);
        gfx_rect(BOT, cx - 7, fy + 2, 14, 1, ch);
        if (r10_meter[i] > 0) r10_meter[i] -= 3;
        int mh = r10_meter[i] * 34 / 127;
        gfx_rect(BOT, cx + 8, 186 - mh, 3, mh, amber);
    }
    int balanced = 0;
    for (int i = 0; i < 5; i++) if (st->fader[i] >= 8 && st->fader[i] <= 13) balanced++;
    if (__builtin_popcount(st->moved) >= 2 && balanced >= 4) chk[0] = 1;
    for (int i = 0; i < 5; i++) if (st->ins[i]) chk[1] = 1;
    if (st->bars >= 8) chk[2] = 1;
}

void r10_play(u8 *s, int t) { if (t == 0) clock_set(&r10_clk, 100); r10_tick((S10 *)s); }
void r10_leave(void) {}

// =================================================================== 11 SOFTWARE
typedef struct { u8 init; s8 playing[4]; s8 queued[4]; u8 cab[3]; u8 launches; u8 scene; } S11;
static Clock r11_clk;
static const char *R11P[4][4] = {
    { "K...S...K.K.S...", "K...K...K...K...", "K..K..S.K.K...S.", "K.......S......." },
    { "A..A..A.A..A..A.", "AaAaAaAaAaAaAaAa", "A...A.A...A.A...", "A.......A......." },
    { "..X...X...X...X.", "X.......X.......", "X..X..X...X..X..", "X..............." },
    { "c.e.g.e.a.g.e.d.", "a...g...e...c...", "e.g.a.c.a.g.e.g.", "c...........d..." } };

void r11_enter(u8 *s)
{
    S11 *st = (S11 *)s;
    if (!st->init) {
        memset(st, 0, sizeof(*st));
        st->init = 1;
        for (int i = 0; i < 4; i++) { st->playing[i] = -1; st->queued[i] = -1; }
        st->playing[0] = 0;
    }
    gfx_load(BOT, &img_bot_11);
    clock_set(&r11_clk, 120);
}

static int r11_note(char c)
{
    switch (c) { case 'c': return 72; case 'd': return 74; case 'e': return 76; case 'g': return 79; case 'a': return 81; }
    return 0;
}

static void r11_tick(S11 *st)
{
    if (!clock_tick(&r11_clk)) return;
    int s = r11_clk.step & 15, bar = (r11_clk.step / 16) & 3;
    if (s == 0)
        for (int c = 0; c < 4; c++)
            if (st->queued[c] != -1) { st->playing[c] = st->queued[c] == -2 ? -1 : st->queued[c]; st->queued[c] = -1; }
    static const int roots[4] = { 45, 41, 48, 43 };
    int f = fps16(120);
    bool kick = false;
    bool crush = st->cab[1], delay = st->cab[0], side = st->cab[2];
    for (int c = 0; c < 4; c++) {
        int p = st->playing[c];
        if (p < 0) continue;
        char ch = R11P[c][p][s];
        if (ch == '.') continue;
        if (c == 0) {
            if (ch == 'K') { drum(D_KICK, 120, 64); kick = true; }
            if (ch == 'S') drum(D_SNARE, 100, 64);
            if ((s & 1) == 0) drum(D_HAT, 40, 84);
        } else if (c == 1) {
            int v = side && (s & 3) == 0 ? 50 : 110;
            tone(crush ? W_SQ : W_SAW, crush ? 1 : 2, roots[bar] - 12 + (ch == 'a' ? 12 : 0), v, 64, f * 2 - 1, 2);
        } else if (c == 2) {
            static const int third[4] = { 3, 4, 4, 3 };
            int v = side && kick ? 25 : 45;
            int notes[3] = { roots[bar] + 12, roots[bar] + 12 + third[bar], roots[bar] + 19 };
            for (int i = 0; i < 3; i++) {
                tone(crush ? W_SQ : W_ORGAN, crush ? 2 : 4, notes[i], v, 40 + i * 24, f * 2, 6);
                if (delay) sched_tone(f * 3, W_ORGAN, 2, notes[i], v / 3, 100 - i * 24, f, 6);
            }
        } else {
            int n = r11_note(ch);
            int v = tone(crush ? W_SQ : W_PULSE, crush ? 2 : 4, n, 60, 90, f * 2, 8);
            tone_env(v, 1, 8, 70);
            if (delay) { sched_tone(f * 3, W_PULSE, 2, n, 30, 40, f * 2, 8); sched_tone(f * 6, W_PULSE, 1, n, 15, 90, f * 2, 8); }
        }
    }
}

void r11_frame(u8 *s, u8 *chk)
{
    S11 *st = (S11 *)s;
    u8 sil = C(0xc7ccd1), olive = C(0x6b7a2a), lime = C(0xb5d334), blk = C(0x151515);
    r11_tick(st);
    gfx_restore_rect(BOT, 0, 20, 156, 172);
    gfx_rect(BOT, 0, 20, 156, 172, sil);
    static const char *CN[4] = { "DRM", "BAS", "CHD", "LED" };
    for (int c = 0; c < 4; c++) gfx_text(BOT, 12 + c * 32, 22, CN[c], blk);
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            int x = 8 + c * 32, y = 32 + r * 32;
            bool play = st->playing[c] == r, q = st->queued[c] == r;
            gfx_rect(BOT, x, y, 28, 28, play ? lime : olive);
            if (q && (frame / 6) % 2) gfx_frame(BOT, x, y, 28, 28, lime);
            if (play) { gfx_rect(BOT, x + 10, y + 9, 2, 10, blk); gfx_rect(BOT, x + 12, y + 10, 2, 8, blk); gfx_rect(BOT, x + 14, y + 11, 2, 6, blk); gfx_rect(BOT, x + 16, y + 13, 2, 2, blk); }
            if (tap_in(x, y, 28, 28)) { st->queued[c] = r; if (st->launches < 255) st->launches++; }
        }
        // scene launch
        int sy = 32 + r * 32;
        gfx_rect(BOT, 138, sy + 8, 2, 12, blk); gfx_rect(BOT, 140, sy + 10, 2, 8, blk); gfx_rect(BOT, 142, sy + 12, 2, 4, blk);
        if (tap_in(134, sy, 22, 28)) { for (int c = 0; c < 4; c++) st->queued[c] = r; st->scene = 1; }
    }
    for (int c = 0; c < 4; c++) {
        gfx_rect(BOT, 16 + c * 32, 166, 12, 12, blk);
        if (tap_in(10 + c * 32, 160, 24, 24)) st->queued[c] = -2;
    }
    // rack back
    gfx_restore_rect(BOT, 156, 20, 100, 172);
    gfx_rect(BOT, 156, 28, 92, 156, blk);
    gfx_rect(BOT, 156, 66, 92, 2, olive); gfx_rect(BOT, 156, 106, 92, 2, olive); gfx_rect(BOT, 156, 146, 92, 2, olive);
    gfx_text(BOT, 162, 32, "DELAY", sil); gfx_text(BOT, 162, 72, "CRUSH", sil); gfx_text(BOT, 162, 112, "SIDECHAIN", sil);
    static const int J[3][4] = { { 172, 52, 228, 52 }, { 172, 92, 228, 92 }, { 172, 132, 228, 132 } };
    for (int k = 0; k < 3; k++) {
        gfx_disc(BOT, J[k][0], J[k][1], 5, sil); gfx_disc(BOT, J[k][0], J[k][1], 2, blk);
        gfx_disc(BOT, J[k][2], J[k][3], 5, sil); gfx_disc(BOT, J[k][2], J[k][3], 2, blk);
        if (st->cab[k]) gfx_curve(BOT, J[k][0], J[k][1], J[k][2], J[k][3], 12, k == 1 ? olive : lime);
        if (tap_in(J[k][0] - 10, J[k][1] - 10, 20, 20) || tap_in(J[k][2] - 10, J[k][3] - 10, 20, 20)) st->cab[k] ^= 1;
    }
    gfx_text(BOT, 162, 160, "TAP 2 JACKS", sil);
    gfx_text(BOT, 162, 170, "TO PATCH", olive);
    if (st->launches >= 3) chk[0] = 1;
    if (st->scene) chk[1] = 1;
    if (st->cab[0] || st->cab[1] || st->cab[2]) chk[2] = 1;
}

void r11_play(u8 *s, int t) { if (t == 0) clock_set(&r11_clk, 120); r11_tick((S11 *)s); }
void r11_leave(void) {}

// =================================================================== 12 TOUCH
typedef struct { u8 x, y; u16 born; u8 rep; } Bloom;
typedef struct { u8 init; u8 note_i, sleep_i, patched, changed, made; Bloom b[12]; } S12;
static int r12_t, r12_code_next;
static const int CODE_NOTES[5] = { 60, 67, 72, 55, 48 };
static const int CODE_SLEEP[3] = { 8, 4, 16 };   // in 16ths: 0.5, 0.25, 1
static const char *SLEEP_TXT[3] = { "0.5", "0.25", "1" };
#define BLOOM_LOOP 360

static int r12_pitch(int y) { int d = (150 - y) * 10 / 130; d = d < 0 ? 0 : d > 9 ? 9 : d; return 55 + SCALE_PENTA[d]; }

static void r12_sound(S12 *st, Bloom *b, int vol)
{
    int n = r12_pitch(b->y);
    int v = tone(W_SINE, 0, n, vol, 20 + b->x * 90 / 152, 50, 80);
    tone_env(v, 2, 60, 40);
    tone(W_TRI, 1, n + 12, vol / 4, 64, 30, 60);
    if (st->patched) sched_tone(20, W_SINE, 0, n + 12, vol / 3, 110 - b->x / 2, 30, 60);
}

static void r12_tick(S12 *st)
{
    r12_t++;
    for (int i = 0; i < 12; i++) {
        Bloom *b = &st->b[i];
        if (!b->born) continue;
        int age = (r12_t - b->born) & 0xFFFF;
        if (age > 0 && age % BLOOM_LOOP == 0) {
            b->rep++;
            if (b->rep > 5) { b->born = 0; continue; }
            r12_sound(st, b, 90 - b->rep * 14);
        }
    }
    if (r12_t >= r12_code_next) {
        int f = fps16(96);
        r12_code_next = r12_t + CODE_SLEEP[st->sleep_i] * f;
        int v = tone(W_EPIANO, 3, CODE_NOTES[st->note_i], 45, 64, f * 2, st->patched ? 40 : 8);
        tone_env(v, 1, 10, 50);
        if (st->patched) sched_tone(f * 3, W_SINE, 0, CODE_NOTES[st->note_i] + 12, 18, 30, f, 30);
    }
}

void r12_enter(u8 *s)
{
    S12 *st = (S12 *)s;
    if (!st->init) { memset(st, 0, sizeof(*st)); st->init = 1; }
    gfx_load(BOT, &img_bot_12);
    r12_t = 1; r12_code_next = 0;
    for (int i = 0; i < 12; i++) st->b[i].born = 0;
}

void r12_frame(u8 *s, u8 *chk)
{
    S12 *st = (S12 *)s;
    u8 slate = C(0x3a4450), sky = C(0x5cb8e6), coral = C(0xff6f5e), white = C(0xfbfbf8);
    r12_tick(st);
    gfx_rect(BOT, 0, 20, 154, 172, white);
    if (tap_in(0, 20, 154, 172)) {
        int slot = 0;
        for (int i = 0; i < 12; i++) if (!st->b[i].born) { slot = i; break; } else if (st->b[i].born < st->b[slot].born) slot = i;
        Bloom *b = &st->b[slot];
        b->x = tx; b->y = ty; b->born = r12_t; b->rep = 0;
        r12_sound(st, b, 100);
        if (st->made < 255) st->made++;
    }
    for (int i = 0; i < 12; i++) {
        Bloom *b = &st->b[i];
        if (!b->born) continue;
        int age = ((r12_t - b->born) & 0xFFFF) % BLOOM_LOOP;
        u8 col = (b->y + b->x) & 1 ? coral : sky;
        int r = 3 + age / 3;
        if (r < 40) gfx_circle(BOT, b->x, b->y, r, col);
        if (r < 24) gfx_circle(BOT, b->x, b->y, r / 2 + 1, col);
        gfx_disc(BOT, b->x, b->y, age < 20 ? 4 : 2, col);
    }
    gfx_rect(BOT, 155, 20, 1, 172, C(0xb8c0c8));
    // code panel
    gfx_restore_rect(BOT, 156, 20, 100, 172);
    gfx_rect(BOT, 164, 28, 84, 80, slate);
    char l2[24], l3[24];
    sprintf(l2, "  PLAY %d", CODE_NOTES[st->note_i]);
    sprintf(l3, "  SLEEP %s", SLEEP_TXT[st->sleep_i]);
    gfx_text(BOT, 168, 36, "LOOP :BEAT", white);
    gfx_text(BOT, 168, 52, l2, coral);
    gfx_text(BOT, 168, 68, l3, coral);
    gfx_text(BOT, 168, 84, "END", white);
    if ((r12_t / 15) % 2) gfx_rect(BOT, 190, 84, 4, 7, coral);
    if (tap_in(164, 48, 84, 14)) { st->note_i = (st->note_i + 1) % 5; st->changed = 1; }
    if (tap_in(164, 64, 84, 14)) { st->sleep_i = (st->sleep_i + 1) % 3; st->changed = 1; }
    gfx_text(BOT, 168, 98, "TAP A NUMBER", sky);
    // patch
    gfx_frame(BOT, 164, 132, 36, 48, slate); gfx_frame(BOT, 212, 132, 36, 48, slate);
    gfx_text(BOT, 168, 136, "CODE", slate); gfx_text(BOT, 216, 136, "VERB", slate);
    gfx_disc(BOT, 182, 166, 4, slate); gfx_disc(BOT, 230, 166, 4, slate);
    if (st->patched) gfx_curve(BOT, 182, 166, 230, 166, 18, sky);
    if (tap_in(170, 154, 26, 26) || tap_in(218, 154, 26, 26)) st->patched ^= 1;
    if (st->made >= 6) chk[0] = 1;
    if (st->changed) chk[1] = 1;
    if (st->patched) chk[2] = 1;
}

void r12_play(u8 *s, int t)
{
    S12 *st = (S12 *)s;
    if (t == 0) {
        r12_t = 1; r12_code_next = 0;
        for (int i = 0; i < 6; i++) { st->b[i].x = 20 + i * 22; st->b[i].y = 40 + (i * 37) % 110; st->b[i].born = 1 + i * 50; st->b[i].rep = 0; }
    }
    for (int i = 0; i < 12; i++) if (st->b[i].born && st->b[i].rep > 4) st->b[i].rep = 0;
    r12_tick(st);
}
void r12_leave(void) {}

// =================================================================== 13 THE LAB
typedef struct { u8 init; u8 drone, tone2, pad, used; u16 turns; u8 knobbed; } S13;
int lab_notes;
static int r13_d1 = -1, r13_d2 = -1, r13_pos, r13_acc, r13_px, r13_py, r13_deg[3], r13_flash[3], r13_auto;
static const int RINGLEN[3] = { 3, 5, 7 };
static const int DRONEROOT[8] = { 45, 43, 41, 48, 40, 38, 47, 50 };

void r13_enter(u8 *s)
{
    S13 *st = (S13 *)s;
    if (!st->init) { memset(st, 0, sizeof(*st)); st->init = 1; st->drone = 0; st->tone2 = 6; }
    gfx_load(BOT, &img_bot_13);
    r13_d1 = r13_d2 = -1;
    r13_deg[0] = 2; r13_deg[1] = 4; r13_deg[2] = 7;
    drag_reset();
}

static void r13_drones(S13 *st)
{
    int root = DRONEROOT[st->drone & 7];
    if (!tone_alive(r13_d1)) { r13_d1 = tone(W_SINE, 0, root, 55, 50, -1, 60); tone_env(r13_d1, 60, 0, 127); }
    if (!tone_alive(r13_d2)) { r13_d2 = tone(W_SAW, 1, root + 7, 25, 78, -1, 60); tone_env(r13_d2, 90, 0, 127); }
    tone_note(r13_d1, root);
    tone_note(r13_d2, root + 7 + (st->tone2 > 10 ? 5 : 0));
}

static void r13_step(S13 *st, int dir)
{
    r13_pos += dir;
    int root = DRONEROOT[st->drone & 7] + 24;
    const int *sc = (st->pad == 1) ? SCALE_MINOR : SCALE_PENTA;
    for (int i = 0; i < 3; i++) {
        if (((r13_pos % RINGLEN[i]) + RINGLEN[i]) % RINGLEN[i] != 0) continue;
        r13_deg[i] += dir > 0 ? 1 : -1;
        if (r13_deg[i] > 9) r13_deg[i] = 2;
        if (r13_deg[i] < 0) r13_deg[i] = 6;
        int n = root + sc[r13_deg[i]] - (i == 0 ? 12 : 0);
        int v = tone(i == 2 ? W_EPIANO : W_TRI, 2 + st->tone2 / 4, n, 80, 30 + i * 34, 30, 40);
        tone_env(v, 1, 30, 40);
        r13_flash[i] = 10;
        lab_notes++;
    }
}

void r13_frame(u8 *s, u8 *chk)
{
    S13 *st = (S13 *)s;
    u8 o = C(0xe0a04b), k = C(0x1d1a17), cr = C(0xf3e9d2), br = C(0x7a3e2a);
    r13_drones(st);
    // crank: any movement around the crank turns it
    bool on_crank = theld && tx >= 180 && ty >= 56 && ty < 150;
    if (on_crank && !tdown) {
        int ax = r13_px - 212, ay = r13_py - 92, bx = tx - 212, by = ty - 92;
        int cross = ax * by - ay * bx;
        int d = abs(tx - r13_px) + abs(ty - r13_py);
        r13_acc += d;
        if (r13_acc >= 14) { r13_acc -= 14; r13_step(st, cross >= 0 ? 1 : -1); st->turns++; }
    }
    if (kheld & KEY_RIGHT) { if (++r13_auto >= 8) { r13_auto = 0; r13_step(st, 1); st->turns++; } }
    if (kheld & KEY_LEFT) { if (++r13_auto >= 8) { r13_auto = 0; r13_step(st, -1); st->turns++; } }
    if (theld) { r13_px = tx; r13_py = ty; }
    // screen rings
    gfx_rect(BOT, 40, 36, 84, 60, k);
    static const int RR[3] = { 24, 14, 6 };
    for (int i = 0; i < 3; i++) {
        gfx_circle(BOT, 82, 66, RR[i], i == 1 ? cr : o);
        int ang = (r13_pos * 32768 / RINGLEN[i] / 4) & 32767;
        int dx = (sinLerp(ang) * RR[i]) >> 12, dy = -(cosLerp(ang) * RR[i]) >> 12;
        if (r13_flash[i] > 0) r13_flash[i]--;
        gfx_rect(BOT, 82 + dx - 2, 66 + dy - 2, r13_flash[i] ? 6 : 4, r13_flash[i] ? 6 : 4, r13_flash[i] ? cr : o);
    }
    gfx_rect(BOT, 81, 38, 2, 4, cr);
    // knobs
    int d = st->drone, t2 = st->tone2;
    drag_val(90, 136, 36, 26, 26, &d, 0, 7, 6);
    drag_val(91, 164, 36, 26, 26, &t2, 0, 15, 4);
    if (d != st->drone || t2 != st->tone2) st->knobbed = 1;
    st->drone = d; st->tone2 = t2;
    gfx_rect(BOT, 136, 36, 52, 26, o);
    knob(148, 48, 10, d * 2, k, cr);
    knob(176, 48, 10, t2, k, cr);
    // pads
    for (int p = 0; p < 2; p++) {
        int x = 136 + p * 28;
        bool sel = st->pad == p;
        gfx_rect(BOT, x, 72, 20, 20, sel ? cr : br);
        gfx_frame(BOT, x, 72, 20, 20, k);
        gfx_text(BOT, x + 7, 78, p ? "B" : "A", sel ? k : cr);
        if (tap_in(x, 70, 22, 24)) { st->pad = p; st->used |= 1 << p; }
    }
    if (kdown & KEY_A) { st->pad = 0; st->used |= 1; }
    if (kdown & KEY_B) { st->pad = 1; st->used |= 2; }
    // crank drawing
    gfx_restore_rect(BOT, 190, 60, 66, 70);
    int ca = (r13_pos * 32768 / 16) & 32767;
    int hx = 212 + ((sinLerp(ca) * 18) >> 12), hy = 92 - ((cosLerp(ca) * 18) >> 12);
    gfx_rect(BOT, 196, 72, 18, 8, k);
    gfx_disc(BOT, 212, 92, 5, k);
    gfx_thick_line(BOT, 212, 92, hx, hy, k);
    gfx_thick_line(BOT, 213, 92, hx + 1, hy, k);
    gfx_rect(BOT, hx - 6, hy - 6, 12, 12, cr);
    gfx_frame(BOT, hx - 6, hy - 6, 12, 12, k);
    gfx_restore_rect(BOT, 0, 140, 256, 52);
    gfx_rect(BOT, 16, 146, 176, 42, gfx_base_px(BOT, 4, 186));
    gfx_text(BOT, 24, 150, "TURN THE CRANK, OR HOLD L/R", br);
    gfx_text(BOT, 24, 162, "PADS: SCALE  KNOBS: DRONE", k);
    char b[24];
    sprintf(b, "%d TURNS", st->turns / 8);
    gfx_text(BOT, 24, 176, b, br);
    if (st->turns >= 24) chk[0] = 1;
    if (st->used == 3) chk[1] = 1;
    if (st->knobbed) chk[2] = 1;
}

void r13_play(u8 *s, int t)
{
    S13 *st = (S13 *)s;
    if (t == 0) { r13_d1 = r13_d2 = -1; }
    r13_drones(st);
    if (t % 10 == 0) r13_step(st, (t / 400) % 2 ? -1 : 1);
}
void r13_leave(void) { if (r13_d1 >= 0) tone_off(r13_d1); if (r13_d2 >= 0) tone_off(r13_d2); r13_d1 = r13_d2 = -1; }
