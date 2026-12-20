// Shared helpers for room devices.
#pragma once
#include "game.h"

// colour shortcut on the bottom screen
static inline u8 C(u32 rgb) { return gfx_col(BOT, rgb); }

// knob: disc with an indicator for value 0..15
void knob(int cx, int cy, int r, int val, u8 body, u8 mark);
// drag a value with the stylus; returns true while this control is grabbed
bool drag_val(int id, int x, int y, int w, int h, int *val, int lo, int hi, int px_per_step);
int  drag_active(void);
void drag_reset(void);

// frames per 16th note
static inline int fps16(int bpm) { return 900 / (bpm > 0 ? bpm : 120); }

extern const int SCALE_PENTA[];
extern const int SCALE_MINOR[];

// room tables
void r00_enter(u8 *s); void r00_frame(u8 *s, u8 *c); void r00_play(u8 *s, int t); void r00_leave(void);
void r01_enter(u8 *s); void r01_frame(u8 *s, u8 *c); void r01_play(u8 *s, int t); void r01_leave(void);
void r02_enter(u8 *s); void r02_frame(u8 *s, u8 *c); void r02_play(u8 *s, int t); void r02_leave(void);
void r03_enter(u8 *s); void r03_frame(u8 *s, u8 *c); void r03_play(u8 *s, int t); void r03_leave(void);
void r04_enter(u8 *s); void r04_frame(u8 *s, u8 *c); void r04_play(u8 *s, int t); void r04_leave(void);
void r05_enter(u8 *s); void r05_frame(u8 *s, u8 *c); void r05_play(u8 *s, int t); void r05_leave(void);
void r06_enter(u8 *s); void r06_frame(u8 *s, u8 *c); void r06_play(u8 *s, int t); void r06_leave(void);
void r07_enter(u8 *s); void r07_frame(u8 *s, u8 *c); void r07_play(u8 *s, int t); void r07_leave(void);
void r08_enter(u8 *s); void r08_frame(u8 *s, u8 *c); void r08_play(u8 *s, int t); void r08_leave(void);
void r09_enter(u8 *s); void r09_frame(u8 *s, u8 *c); void r09_play(u8 *s, int t); void r09_leave(void);
void r10_enter(u8 *s); void r10_frame(u8 *s, u8 *c); void r10_play(u8 *s, int t); void r10_leave(void);
void r11_enter(u8 *s); void r11_frame(u8 *s, u8 *c); void r11_play(u8 *s, int t); void r11_leave(void);
void r12_enter(u8 *s); void r12_frame(u8 *s, u8 *c); void r12_play(u8 *s, int t); void r12_leave(void);
void r13_enter(u8 *s); void r13_frame(u8 *s, u8 *c); void r13_play(u8 *s, int t); void r13_leave(void);
