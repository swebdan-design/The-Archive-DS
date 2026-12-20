#pragma once
#include <nds/ndstypes.h>

#define NROOMS 14

typedef struct {
    const char *name;        // room name
    const char *object;      // object in Grandad's box
    const char *daw;         // DAW block added
    u32 pal[4];              // darkest .. lightest
    u32 accent;              // signature colour for the DAW lane
    const char *intro[7];    // Grandad's notes, NULL terminated
    const char *checks[3];   // challenge checklist
    const char *zine_title;
    const char *zine[3];     // Noise Floor pages, NULL terminated
    const char *index[8];    // Archive Index entries "YEAR|THING|PEOPLE", NULL terminated
} RoomText;

extern const RoomText ROOMS[NROOMS];
extern const char *STORY_OPEN[];
extern const char *LAB_REVEAL[];
extern const char *LESSON[];
extern const char *CREDITS[];
extern const char *NOTEBOOK_PROMPTS[];
