// The Archive - software synth on the DS sound hardware.
#pragma once
#include <nds.h>
#include <stdbool.h>

enum { W_SINE, W_TRI, W_SAW, W_SQ, W_PULSE, W_ORGAN, W_EPIANO, W_COUNT };
enum { D_KICK, D_SNARE, D_HAT, D_OHAT, D_CLAP, D_RIM, D_TOM, D_COUNT };

void audio_init(void);
void audio_tick(void);
void audio_stop_all(void);
int  audio_active_voices(void);
void audio_master(int vol);     // 0..127 master scaler for everything started afterwards

// tones: len = frames held (-1 until tone_off), rel = release frames
int  tone(int wave, int bright, int midi, int vol, int pan, int len, int rel);
void tone_env(int v, int atk, int dec, int sus);  // sus 0..127 fraction of vol
void tone_off(int v);
void tone_hz(int v, int hz);
void tone_note(int v, int midi);
void tone_vol(int v, int vol);
bool tone_alive(int v);
int  drum(int kind, int vol, int pan);
int  pcm(const s8 *data, int len, int rate, int vol, int pan, bool loop, int rel);
int  pcm_rate(int v, int rate);

// delayed events (echo, generative)
void sched_tone(int delay, int wave, int bright, int midi, int vol, int pan, int len, int rel);
void sched_drum(int delay, int kind, int vol, int pan);
void sched_clear(void);

int  midi_hz(int m);
u32  rnd(void);
int  rndn(int n);

typedef struct { int bpm, acc, step; } Clock;
void clock_set(Clock *c, int bpm);
int  clock_tick(Clock *c);    // 1 when a new 16th step begins (c->step updated)

// generated sample library
typedef struct { s8 *data; int len; int rate; } Sample;
extern Sample S_tape, S_birds, S_gate, S_rain, S_break, S_crowd, S_scratch;
extern s8 *tape_rev;   // reversed copy of S_tape

// microphone
#define MIC_RATE 8000
bool mic_start(s8 *buf, int len);    // records len bytes (signed 8-bit); returns false if unavailable
bool mic_busy(void);
int  mic_level(void);                // 0..127 recent peak
int  mic_peak(void);                 // peak of last finished recording
