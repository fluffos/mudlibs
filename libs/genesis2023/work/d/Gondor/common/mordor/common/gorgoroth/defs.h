#ifndef __GONDOR_GORGOROTH_DEFS_H__
#define __GONDOR_GORGOROTH_DEFS_H__

#include "/d/Gondor/common/mordor/sys/defs.h"

#undef DIR
#define DIR  (GORGOROTH + "road/")
#undef ROOM
#define ROOM DIR
#undef MORDOR_LIB
#define MORDOR_LIB MORDOR_STD
#ifndef MORDOR_ROOM_SOUND_EFFECT
#define MORDOR_ROOM_SOUND_EFFECT "_mordor_room_sound_effect"
#endif

#endif
