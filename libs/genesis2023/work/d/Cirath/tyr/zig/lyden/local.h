/*
 * Local definitions for /d/Cirath/tyr/zig/lyden/
 */

#ifndef CIRATH_TYR_ZIG_LYDEN_LOCAL_H
#define CIRATH_TYR_ZIG_LYDEN_LOCAL_H

#include "/d/Cirath/tyr/zig/defs.h"

#define LYDEN      (ZIG + "lyden/")
#define LYDEN_ARM  (LYDEN + "arm/")
#define LYDEN_NPC  (LYDEN + "npc/")
#define LYDEN_OBJ  (LYDEN + "obj/")
#define LYDEN_WEP  (LYDEN + "wep/")

#ifndef ARM
#define ARM LYDEN_ARM
#endif
#ifndef NPC
#define NPC LYDEN_NPC
#endif
#ifndef OBJ
#define OBJ LYDEN_OBJ
#endif
#ifndef WEP
#define WEP LYDEN_WEP
#endif

#ifndef C_I_AM_DEFILER
#define C_I_AM_DEFILER "_i_am_defiler"
#endif
#ifndef C_I_AM_PRESERVER
#define C_I_AM_PRESERVER "_i_am_preserver"
#endif

#endif
