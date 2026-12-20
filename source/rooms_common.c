#include "rooms.h"
#include <math.h>

const int SCALE_PENTA[] = { 0, 2, 4, 7, 9, 12, 14, 16, 19, 21, 24, 26, 28, 31, 33, 36 };
const int SCALE_MINOR[] = { 0, 2, 3, 5, 7, 8, 10, 12, 14, 15, 17, 19, 20, 22, 24, 26 };

static int kdx[16], kdy[16];
static bool kinit;

void knob(int cx, int cy, int r, int val, u8 body, u8 mark)
{
    if (!kinit) {
        for (int i = 0; i < 16; i++) {
            float a = (-135.0f + 270.0f * i / 15.0f) * (float)M_PI / 180.0f;
            kdx[i] = (int)(sinf(a) * 256);
            kdy[i] = (int)(-cosf(a) * 256);
        }
        kinit = true;
    }
    if (val < 0) val = 0;
    if (val > 15) val = 15;
    gfx_disc(BOT, cx, cy, r, body);
    int ex = cx + kdx[val] * (r - 1) / 256, ey = cy + kdy[val] * (r - 1) / 256;
    gfx_thick_line(BOT, cx, cy, ex, ey, mark);
}

static int grab = -1, grab_start;

bool drag_val(int id, int x, int y, int w, int h, int *val, int lo, int hi, int pps)
{
    if (tdown && tx >= x && tx < x + w && ty >= y && ty < y + h) { grab = id; grab_start = *val; }
    if (grab == id) {
        if (!theld) { grab = -1; return false; }
        int v = grab_start + (tpy - ty) / (pps > 0 ? pps : 4);
        if (v < lo) v = lo;
        if (v > hi) v = hi;
        *val = v;
        return true;
    }
    return false;
}

int drag_active(void) { return grab; }
void drag_reset(void) { grab = -1; }

const RoomDef ROOMDEF[NROOMS] = {
    { r00_enter, r00_frame, r00_play, r00_leave },
    { r01_enter, r01_frame, r01_play, r01_leave },
    { r02_enter, r02_frame, r02_play, r02_leave },
    { r03_enter, r03_frame, r03_play, r03_leave },
    { r04_enter, r04_frame, r04_play, r04_leave },
    { r05_enter, r05_frame, r05_play, r05_leave },
    { r06_enter, r06_frame, r06_play, r06_leave },
    { r07_enter, r07_frame, r07_play, r07_leave },
    { r08_enter, r08_frame, r08_play, r08_leave },
    { r09_enter, r09_frame, r09_play, r09_leave },
    { r10_enter, r10_frame, r10_play, r10_leave },
    { r11_enter, r11_frame, r11_play, r11_leave },
    { r12_enter, r12_frame, r12_play, r12_leave },
    { r13_enter, r13_frame, r13_play, r13_leave },
};
