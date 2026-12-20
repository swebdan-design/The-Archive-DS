// The Archive - shared game state, UI helpers and room interface.
#pragma once
#include <nds.h>
#include <stdbool.h>
#include "gfx.h"
#include "audio.h"
#include "text.h"

#define STATE_BYTES 160
#define DRAW_W 128
#define DRAW_H 96

typedef struct {
    u32 magic;
    u8 version;
    u8 hero;              // 0 girl, 1 boy
    char name[10];
    u16 done;             // bit per room completed
    u16 recorded;         // bit per room with a mixtape track
    u16 zines;            // bit per zine read
    u32 frames;           // play time
    u8 room[NROOMS][STATE_BYTES];
    u8 drawing[DRAW_W * DRAW_H / 8]; // the last page, 1 bit per pixel
    u8 finished;
} SaveData;

extern SaveData save;
extern bool save_ok;     // a save card is available

// input, updated once per frame
extern u32 kdown, kheld, kup;
extern bool tdown, theld, tup;
extern int tx, ty, tpx, tpy;   // touch now, touch at press
extern u32 frame;

void input_update(void);
bool tap_in(int x, int y, int w, int h);      // pressed this frame inside rect
bool held_in(int x, int y, int w, int h);
bool any_advance(void);                       // A or a tap anywhere

// UI on the bottom screen using the room palette
typedef struct { u8 c[4]; } Pal4;
Pal4 pal4(int s, const u32 *pal);
bool ui_button(int x, int y, int w, int h, const char *label, u8 bg, u8 fg, bool lit);
void ui_box(int s, int x, int y, int w, int h, u8 bg, u8 fg);

// top screen
void top_room(int r);                         // room art + player sprite
void top_box_text(int r, const char *txt);    // dialogue box text
void top_checks(int r, const u8 *chk, const char *hint);
void draw_hero(int s, int x, int y, int pose, bool mirror, const u8 *rolecol, int scale);
void hero_roles(int r, u8 *rolecol);
enum { POSE_FRONT, POSE_BACK, POSE_SIDE, POSE_WALK, POSE_SIT };

// rooms
typedef struct {
    void (*enter)(u8 *st);          // set up bottom screen and engine (state may be zeroed = fresh)
    void (*frame)(u8 *st, u8 *chk); // input, draw, sound; sets chk[0..2]
    void (*play)(u8 *st, int t);    // headless playback for the mixtape (t = frames since start)
    void (*leave)(void);
} RoomDef;

extern const RoomDef ROOMDEF[NROOMS];
extern s8 *field_slot[3];           // Listening room recordings (shared with sampler, studio)
extern bool field_have[3];
extern s8 *note_slot[4];            // field notebook
extern bool note_have[4];
#define FIELD_LEN (MIC_RATE * 2)

void save_write(void);
int  game_mixtape_room(void);
