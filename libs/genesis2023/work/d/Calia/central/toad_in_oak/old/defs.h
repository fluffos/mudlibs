#include "../defs.h"

#undef TOAD_IN_OAK_ROOMS
#undef TOAD_IN_OAK_OBJECTS
#undef TOAD_IN_OAK_ANIMALS
#undef TOAD_IN_OAK_SPECIALS
#define TOAD_IN_OAK_ROOMS           TOAD_IN_OAK + "old/rooms/"
#define TOAD_IN_OAK_OBJECTS         TOAD_IN_OAK + "old/objects/"
#define TOAD_IN_OAK_ANIMALS         TOAD_IN_OAK + "old/animals/"
#define TOAD_IN_OAK_SPECIALS        TOAD_IN_OAK + "old/specials/"
#undef TOAD_IN_OAK_CONTROL_ROOM
#define TOAD_IN_OAK_CONTROL_ROOM    TOAD_IN_OAK_SPECIALS + "control_room.c"

#undef TOAD_IN_OAK_ROOMS_GROUND
#undef TOAD_IN_OAK_ROOMS_LOW
#undef TOAD_IN_OAK_ROOMS_MIDDLE
#define TOAD_IN_OAK_ROOMS_GROUND        TOAD_IN_OAK_ROOMS + "ground/"
#define TOAD_IN_OAK_ROOMS_LOW           TOAD_IN_OAK_ROOMS + "low/" 
#define TOAD_IN_OAK_ROOMS_MIDDLE        TOAD_IN_OAK_ROOMS + "middle/"

