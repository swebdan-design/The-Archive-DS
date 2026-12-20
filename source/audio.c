#include "audio.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>

#define TL 64
#define NB 8
static s8 tab64[W_COUNT][NB][TL] __attribute__((aligned(4)));
static s8 tab32[W_COUNT][NB][TL / 2] __attribute__((aligned(4)));

typedef struct {
    int ch;          // hardware channel id, -1 = free
    int vol;         // peak volume
    int cur;         // current volume
    int atk, dec, sus;
    int age;
    int len;         // frames to hold (-1 = until off)
    int rel, relcnt; // release
    bool releasing;
    int wave, bright, kind; // kind 0 tone, 1 pcm, 2 drum
} Voice;

#define MAXV 16
static Voice voices[MAXV];
static int master = 127;

typedef struct { int delay; int type; int a, b, c, d, e, f, g; } Event;
#define MAXE 48
static Event events[MAXE];

static u32 rs = 0x13572468;
u32 rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
int rndn(int n) { return n > 0 ? (int)(rnd() % (u32)n) : 0; }

Sample S_tape, S_birds, S_gate, S_rain, S_break, S_crowd, S_scratch;
s8 *tape_rev;
static Sample drums[D_COUNT];

static int midi_hz_tab[128];
int midi_hz(int m)
{
    if (m < 0) m = 0;
    if (m > 127) m = 127;
    return midi_hz_tab[m];
}

static float SL[1024];
static inline float lsin(float cycles)   // sine of a phase given in cycles
{
    int i = (int)(cycles * 1024.0f);
    return SL[i & 1023];
}
#define SINC(ph) lsin((ph) * (1.0f / (2.0f * (float)M_PI)) + 64.0f)
static inline float fexp(float x)
{
    if (x < -30.0f) return 0.0f;
    float y = 1.0f + x / 256.0f;
    if (y < 0) return 0.0f;
    y *= y; y *= y; y *= y; y *= y; y *= y; y *= y; y *= y; y *= y;
    return y;
}
static inline float fmodq(float a, float b) { int k = (int)(a / b); return a - k * b; }

static s8 clip8(float v)
{
    int i = (int)(v * 127.0f);
    if (i > 127) i = 127;
    if (i < -127) i = -127;
    return (s8)i;
}

static void build_tables(void)
{
    for (int i = 0; i < 1024; i++) SL[i] = sinf(2.0f * (float)M_PI * i / 1024.0f);
    static const int harm[NB] = { 1, 2, 3, 4, 6, 9, 13, 20 };
    for (int b = 0; b < NB; b++) {
        int H = harm[b];
        for (int i = 0; i < TL; i++) {
            float cy = (float)i / TL;
            float saw = 0, sq = 0, pul = 0, org = 0;
            for (int h = 1; h <= H; h++) {
                float sh = lsin(cy * h);
                saw += sh / h;
                if (h & 1) sq += sh / h;
                pul += sh * lsin(h * 0.125f) / h;
            }
            org = lsin(cy) + 0.5f * lsin(2 * cy) + (b > 2 ? 0.3f * lsin(4 * cy) : 0) + (b > 4 ? 0.2f * lsin(8 * cy) : 0);
            float tri = 0;
            for (int h = 1; h <= 2 * H + 1; h += 2) tri += ((h / 2) & 1 ? -1.0f : 1.0f) * lsin(cy * h) / (h * h);
            float ep = lsin(cy) + 0.25f * lsin(cy * 3) * (b / 7.0f) + 0.15f * lsin(cy * 5) * (b / 7.0f);
            tab64[W_SINE][b][i] = clip8(lsin(cy) * 0.95f);
            tab64[W_TRI][b][i] = clip8(tri * 0.78f);
            tab64[W_SAW][b][i] = clip8(saw * 0.55f);
            tab64[W_SQ][b][i] = clip8(sq * 0.85f);
            tab64[W_PULSE][b][i] = clip8(pul * 0.75f);
            tab64[W_ORGAN][b][i] = clip8(org * 0.5f);
            tab64[W_EPIANO][b][i] = clip8(ep * 0.7f);
        }
        for (int w = 0; w < W_COUNT; w++)
            for (int i = 0; i < TL / 2; i++) tab32[w][b][i] = tab64[w][b][i * 2];
    }
    DC_FlushRange(tab64, sizeof(tab64));
    DC_FlushRange(tab32, sizeof(tab32));
}

static s8 *alloc_smp(int len)
{
    len = (len + 3) & ~3;
    s8 *p = memalign(4, len);
    memset(p, 0, len);
    return p;
}

static float nz(void) { return ((int)(rnd() & 0xFFFF) - 32768) / 32768.0f; }

static void mk_drum(Sample *s, int kind, float scale)
{
    int rate = 16384;
    float dur = kind == D_KICK ? 0.32f : kind == D_SNARE ? 0.2f : kind == D_HAT ? 0.06f :
                kind == D_OHAT ? 0.3f : kind == D_CLAP ? 0.22f : kind == D_RIM ? 0.05f : 0.3f;
    int n = (int)(rate * dur);
    s->data = alloc_smp(n);
    s->len = (n + 3) & ~3;
    s->rate = rate;
    float ph = 0, prev = 0;
    for (int i = 0; i < n; i++) {
        float t = (float)i / rate, v = 0;
        switch (kind) {
        case D_KICK: { float f = 45 + 110 * fexp(-t * 28); ph += 2 * (float)M_PI * f / rate; v = SINC(ph) * fexp(-t * 9) + (i < 40 ? nz() * 0.4f : 0); break; }
        case D_SNARE: { ph += 2 * (float)M_PI * 185 / rate; v = 0.45f * SINC(ph) * fexp(-t * 30) + 0.75f * nz() * fexp(-t * 18); break; }
        case D_HAT: { float x = nz(); v = (x - prev) * 0.7f * fexp(-t * 70); prev = x; break; }
        case D_OHAT: { float x = nz(); v = (x - prev) * 0.6f * fexp(-t * 11); prev = x; break; }
        case D_CLAP: { float env = 0; for (int k = 0; k < 3; k++) { float tt = t - k * 0.012f; if (tt >= 0) env += fexp(-tt * (k == 2 ? 22 : 180)); } v = nz() * 0.7f * env; break; }
        case D_RIM: { ph += 2 * (float)M_PI * 1700 / rate; v = SINC(ph) * fexp(-t * 90) + nz() * 0.3f * fexp(-t * 200); break; }
        case D_TOM: { float f = 90 + 70 * fexp(-t * 12); ph += 2 * (float)M_PI * f / rate; v = SINC(ph) * fexp(-t * 7); break; }
        }
        s->data[i] = clip8(v * scale);
    }
    DC_FlushRange(s->data, s->len);
}

static void mix_drum(s8 *buf, int len, int rate, int at, int kind, float g)
{
    Sample *d = &drums[kind];
    for (int i = 0; i < d->len; i++) {
        int j = at + (int)((long long)i * rate / d->rate);
        if (j >= len) break;
        int v = buf[j] + (int)(d->data[i] * g);
        if (v > 127) v = 127;
        if (v < -127) v = -127;
        buf[j] = (s8)v;
    }
}

static void build_samples(void)
{
    for (int k = 0; k < D_COUNT; k++) mk_drum(&drums[k], k, 1.0f);
    int R = 11025;
    // Grandad's tape: a bell, footsteps and a passing train rhythm
    {
        int n = (int)(R * 1.6f);
        S_tape.data = alloc_smp(n); S_tape.len = (n + 3) & ~3; S_tape.rate = R;
        for (int i = 0; i < n; i++) {
            float t = (float)i / R, v = 0;
            float tb = t;
            v += 0.5f * SINC(2 * (float)M_PI * 523 * tb) * fexp(-tb * 3.2f);
            v += 0.3f * SINC(2 * (float)M_PI * 1444 * tb) * fexp(-tb * 5);
            v += 0.18f * SINC(2 * (float)M_PI * 2830 * tb) * fexp(-tb * 8);
            for (int k = 0; k < 6; k++) {
                float tt = t - 0.4f - k * 0.2f;
                if (tt >= 0 && tt < 0.08f) v += nz() * 0.55f * fexp(-tt * 60) + 0.4f * SINC(2 * (float)M_PI * (k & 1 ? 140 : 110) * tt) * fexp(-tt * 40);
            }
            S_tape.data[i] = clip8(v * 0.9f);
        }
        DC_FlushRange(S_tape.data, S_tape.len);
        tape_rev = alloc_smp(S_tape.len);
        for (int i = 0; i < S_tape.len; i++) tape_rev[i] = S_tape.data[S_tape.len - 1 - i];
        DC_FlushRange(tape_rev, S_tape.len);
    }
    // birds: rising chirps
    {
        int n = (int)(R * 1.6f);
        S_birds.data = alloc_smp(n); S_birds.len = (n + 3) & ~3; S_birds.rate = R;
        float ph = 0;
        for (int i = 0; i < n; i++) {
            float t = (float)i / R, v = 0;
            float c = fmodq(t, 0.4f);
            int idx = (int)(t / 0.4f);
            if (c < 0.12f) {
                float f = 2200 + (idx & 1 ? 1500 : 900) * (c / 0.12f) + 300 * SINC(c * 200);
                ph += 2 * (float)M_PI * f / R;
                v = SINC(ph) * SINC((float)M_PI * c / 0.12f) * 0.8f;
            }
            float c2 = fmodq(t + 0.2f, 0.53f);
            if (c2 < 0.06f) v += SINC(2 * (float)M_PI * (3100 - 9000 * c2) * c2) * 0.4f * SINC((float)M_PI * c2 / 0.06f);
            S_birds.data[i] = clip8(v);
        }
        DC_FlushRange(S_birds.data, S_birds.len);
    }
    // gate: metallic clank and squeak
    {
        int n = (int)(R * 1.2f);
        S_gate.data = alloc_smp(n); S_gate.len = (n + 3) & ~3; S_gate.rate = R;
        for (int i = 0; i < n; i++) {
            float t = (float)i / R, v = 0;
            if (t < 0.5f) v += 0.35f * SINC(2 * (float)M_PI * (900 + 300 * SINC(t * 9)) * t) * SINC((float)M_PI * t / 0.5f) * 0.6f;
            float tt = t - 0.55f;
            if (tt >= 0) {
                v += 0.5f * SINC(2 * (float)M_PI * 320 * tt) * fexp(-tt * 6) + 0.35f * SINC(2 * (float)M_PI * 871 * tt) * fexp(-tt * 9)
                   + 0.25f * SINC(2 * (float)M_PI * 1453 * tt) * fexp(-tt * 12) + (tt < 0.01f ? nz() * 0.8f : 0);
            }
            S_gate.data[i] = clip8(v);
        }
        DC_FlushRange(S_gate.data, S_gate.len);
    }
    // rain: soft noise bed with drops
    {
        int n = (int)(R * 1.6f);
        S_rain.data = alloc_smp(n); S_rain.len = (n + 3) & ~3; S_rain.rate = R;
        float lp = 0;
        for (int i = 0; i < n; i++) {
            lp = lp * 0.85f + nz() * 0.15f;
            float v = lp * 0.9f;
            if (rndn(700) == 0) v += 0.6f;
            S_rain.data[i] = clip8(v * 0.8f);
        }
        for (int k = 0; k < 40; k++) {
            int at = rndn(n - 200);
            for (int i = 0; i < 160; i++) {
                int v = S_rain.data[at + i] + (int)(SINC(i * 0.9f) * 50 * fexp(-i / 30.0f));
                S_rain.data[at + i] = v > 127 ? 127 : v < -127 ? -127 : v;
            }
        }
        DC_FlushRange(S_rain.data, S_rain.len);
    }
    // break: two bars at 96 bpm, 8192 Hz
    {
        int rate = 8192, bpm = 96;
        int step = rate * 60 / bpm / 4;
        int n = step * 32;
        S_break.data = alloc_smp(n); S_break.len = (n + 3) & ~3; S_break.rate = rate;
        static const char *pat[3] = { "K.K...K...KK..K.K.K...K....K....", "....S.....S.S..S....S..S..S.S...", "H.H.H.H.H.HHH.H.H.H.H.H.H.HHO.H." };
        for (int i = 0; i < 32; i++) {
            if (pat[0][i] == 'K') mix_drum(S_break.data, n, rate, i * step, D_KICK, 0.8f);
            if (pat[1][i] == 'S') mix_drum(S_break.data, n, rate, i * step, D_SNARE, 0.7f);
            if (pat[2][i] == 'H') mix_drum(S_break.data, n, rate, i * step, D_HAT, 0.45f);
            if (pat[2][i] == 'O') mix_drum(S_break.data, n, rate, i * step, D_OHAT, 0.45f);
        }
        DC_FlushRange(S_break.data, S_break.len);
    }
    // crowd cheer
    {
        int n = (int)(R * 1.2f);
        S_crowd.data = alloc_smp(n); S_crowd.len = (n + 3) & ~3; S_crowd.rate = R;
        float lp = 0;
        for (int i = 0; i < n; i++) {
            float t = (float)i / R;
            lp = lp * 0.6f + nz() * 0.4f;
            float env = t < 0.2f ? t / 0.2f : fexp(-(t - 0.2f) * 1.5f);
            float v = lp * env * 0.8f;
            if (rndn(900) == 0) v += 0.5f;
            S_crowd.data[i] = clip8(v);
        }
        DC_FlushRange(S_crowd.data, S_crowd.len);
    }
    // scratch swoosh
    {
        int n = (int)(R * 0.25f);
        S_scratch.data = alloc_smp(n); S_scratch.len = (n + 3) & ~3; S_scratch.rate = R;
        float ph = 0;
        for (int i = 0; i < n; i++) {
            float t = (float)i / n;
            ph += 2 * (float)M_PI * (300 + 900 * SINC((float)M_PI * t)) / R;
            S_scratch.data[i] = clip8((0.5f * SINC(ph) + 0.4f * nz()) * SINC((float)M_PI * t));
        }
        DC_FlushRange(S_scratch.data, S_scratch.len);
    }
}

void audio_init(void)
{
    soundEnable();
    soundSetMasterVolume(127);
    for (int m = 0; m < 128; m++) midi_hz_tab[m] = (int)(440.0f * powf(2.0f, (m - 69) / 12.0f) + 0.5f);
    for (int i = 0; i < MAXV; i++) voices[i].ch = -1;
    build_tables();
    build_samples();
}

void audio_master(int vol) { master = vol < 0 ? 0 : vol > 127 ? 127 : vol; }

static int scale_vol(int v) { v = v * master / 127; return v < 0 ? 0 : v > 127 ? 127 : v; }

static int grab_voice(void)
{
    int pick = -1, best = -1;
    for (int i = 0; i < MAXV; i++)
        if (voices[i].ch < 0) return i;
    // prefer: releasing voices, then finite notes, then anything; oldest first
    for (int pass = 0; pass < 3 && pick < 0; pass++) {
        best = -1;
        for (int i = 0; i < MAXV; i++) {
            Voice *x = &voices[i];
            bool ok = pass == 0 ? x->releasing : pass == 1 ? (x->len >= 0) : true;
            if (ok && (pick < 0 || x->age > best)) { pick = i; best = x->age; }
        }
    }
    soundKill(voices[pick].ch);
    voices[pick].ch = -1;
    return pick;
}

int audio_active_voices(void)
{
    int n = 0;
    for (int i = 0; i < MAXV; i++) if (voices[i].ch >= 0) n++;
    return n;
}

static void start_voice(int v, int ch, int vol, int len, int rel, int kind)
{
    Voice *x = &voices[v];
    x->ch = ch; x->vol = vol; x->cur = vol; x->atk = 0; x->dec = 0; x->sus = 127;
    x->age = 0; x->len = len; x->rel = rel < 1 ? 1 : rel; x->relcnt = 0; x->releasing = false; x->kind = kind;
}

int tone(int wave, int bright, int midi, int vol, int pan, int len, int rel)
{
    if (bright < 0) bright = 0;
    if (bright >= NB) bright = NB - 1;
    int hz = midi_hz(midi);
    int v = grab_voice();
    int ch;
    int vv = scale_vol(vol);
    if (hz * TL <= 65535)
        ch = soundPlaySample(tab64[wave][bright], SoundFormat_8Bit, TL, hz * TL, vv, pan, true, 0);
    else
        ch = soundPlaySample(tab32[wave][bright], SoundFormat_8Bit, TL / 2, (hz * TL / 2) > 65535 ? 65535 : hz * TL / 2, vv, pan, true, 0);
    if (ch < 0) return -1;
    start_voice(v, ch, vv, len, rel, 0);
    voices[v].wave = wave; voices[v].bright = bright;
    return v;
}

void tone_env(int v, int atk, int dec, int sus)
{
    if (v < 0 || voices[v].ch < 0) return;
    voices[v].atk = atk; voices[v].dec = dec; voices[v].sus = sus;
    if (atk > 0) { voices[v].cur = 0; soundSetVolume(voices[v].ch, 0); }
}

void tone_off(int v)
{
    if (v < 0 || voices[v].ch < 0) return;
    voices[v].releasing = true;
}

void tone_hz(int v, int hz)
{
    if (v < 0 || voices[v].ch < 0) return;
    int f = hz * TL;
    if (f > 65535) f = 65535;
    soundSetFreq(voices[v].ch, f);
}

void tone_note(int v, int midi) { tone_hz(v, midi_hz(midi)); }

void tone_vol(int v, int vol)
{
    if (v < 0 || voices[v].ch < 0) return;
    voices[v].vol = scale_vol(vol);
    if (!voices[v].releasing && voices[v].atk == 0) {
        voices[v].cur = voices[v].vol;
        soundSetVolume(voices[v].ch, voices[v].cur);
    }
}

bool tone_alive(int v) { return v >= 0 && voices[v].ch >= 0; }

int drum(int kind, int vol, int pan)
{
    Sample *d = &drums[kind];
    int v = grab_voice();
    int ch = soundPlaySample(d->data, SoundFormat_8Bit, d->len, d->rate, scale_vol(vol), pan, false, 0);
    if (ch < 0) return -1;
    start_voice(v, ch, scale_vol(vol), d->len * 60 / d->rate + 2, 1, 2);
    return v;
}

int pcm(const s8 *data, int len, int rate, int vol, int pan, bool loop, int rel)
{
    len &= ~3;
    if (len <= 0) return -1;
    int v = grab_voice();
    int ch = soundPlaySample(data, SoundFormat_8Bit, len, rate, scale_vol(vol), pan, loop, 0);
    if (ch < 0) return -1;
    start_voice(v, ch, scale_vol(vol), loop ? -1 : (int)((long long)len * 60 / rate) + 2, rel, 1);
    return v;
}

int pcm_rate(int v, int rate)
{
    if (v < 0 || voices[v].ch < 0) return -1;
    soundSetFreq(voices[v].ch, rate > 65535 ? 65535 : rate);
    return 0;
}

void sched_tone(int delay, int wave, int bright, int midi, int vol, int pan, int len, int rel)
{
    for (int i = 0; i < MAXE; i++)
        if (events[i].type == 0) {
            events[i] = (Event){ delay, 1, wave, bright, midi, vol, pan, len, rel };
            return;
        }
}

void sched_drum(int delay, int kind, int vol, int pan)
{
    for (int i = 0; i < MAXE; i++)
        if (events[i].type == 0) {
            events[i] = (Event){ delay, 2, kind, vol, pan, 0, 0, 0, 0 };
            return;
        }
}

void sched_clear(void) { memset(events, 0, sizeof(events)); }

void audio_tick(void)
{
    for (int i = 0; i < MAXE; i++) {
        Event *e = &events[i];
        if (!e->type) continue;
        if (--e->delay <= 0) {
            if (e->type == 1) tone(e->a, e->b, e->c, e->d, e->e, e->f, e->g);
            else drum(e->a, e->b, e->c);
            e->type = 0;
        }
    }
    for (int i = 0; i < MAXV; i++) {
        Voice *x = &voices[i];
        if (x->ch < 0) continue;
        x->age++;
        int newv = x->cur;
        if (x->releasing) {
            x->relcnt++;
            newv = x->cur - (x->vol / x->rel + 1);
            if (newv <= 0 || x->relcnt > x->rel) {
                soundKill(x->ch);
                x->ch = -1;
                continue;
            }
        } else {
            if (x->atk > 0 && x->age <= x->atk) newv = x->vol * x->age / x->atk;
            else if (x->dec > 0 && x->age <= x->atk + x->dec) {
                int t = x->age - x->atk;
                int susv = x->vol * x->sus / 127;
                newv = x->vol - (x->vol - susv) * t / x->dec;
            } else if (x->atk > 0 || x->dec > 0) newv = x->vol * x->sus / 127;
            if (x->len >= 0 && x->age >= x->len) {
                if (x->kind == 0) x->releasing = true;
                else { soundKill(x->ch); x->ch = -1; continue; }
            }
        }
        if (newv != x->cur) {
            x->cur = newv < 0 ? 0 : newv;
            soundSetVolume(x->ch, x->cur);
        }
    }
}

void audio_stop_all(void)
{
    sched_clear();
    for (int i = 0; i < MAXV; i++)
        if (voices[i].ch >= 0) { soundKill(voices[i].ch); voices[i].ch = -1; }
}

void clock_set(Clock *c, int bpm) { c->bpm = bpm; c->acc = 0; c->step = -1; }

int clock_tick(Clock *c)
{
    c->acc += c->bpm * 4;
    if (c->step < 0) { c->step = 0; return 1; }
    if (c->acc >= 3600) { c->acc -= 3600; c->step++; return 1; }
    return 0;
}

// ---------------------------------------------------------------- mic
static u8 micbuf[2048] __attribute__((aligned(32)));
static s8 *mic_dst;
static int mic_len, mic_pos, mic_lvl, mic_pk;
static volatile bool mic_on;

static void mic_cb(void *completed, int length)
{
    DC_InvalidateRange(completed, length);
    u8 *src = completed;
    int pk = 0;
    for (int i = 0; i < length && mic_pos < mic_len; i++) {
        int s = (int)src[i] - 128;
        mic_dst[mic_pos++] = (s8)s;
        int a = s < 0 ? -s : s;
        if (a > pk) pk = a;
    }
    mic_lvl = pk;
    if (pk > mic_pk) mic_pk = pk;
    if (mic_pos >= mic_len) {
        soundMicOff();
        DC_FlushRange(mic_dst, mic_len);
        mic_on = false;
    }
}

bool mic_start(s8 *buf, int len)
{
    mic_dst = buf; mic_len = len; mic_pos = 0; mic_lvl = 0; mic_pk = 0;
    memset(buf, 0, len);
    mic_on = true;
    if (!soundMicRecord(micbuf, sizeof(micbuf), MicFormat_8Bit, MIC_RATE, mic_cb)) {
        mic_on = false;
        return false;
    }
    return true;
}

bool mic_busy(void) { return mic_on; }
int mic_level(void) { return mic_lvl; }
int mic_peak(void) { return mic_pk; }
