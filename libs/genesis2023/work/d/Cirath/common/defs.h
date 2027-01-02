/*
 * Common definitions for /d/Cirath/
 */

#ifndef CIRATH_COMMON_DEFS_H
#define CIRATH_COMMON_DEFS_H

#include <stdproperties.h>
#include <macros.h>
#include <ss_types.h>
#include <wa_types.h>

#define DOMAIN       "/d/Cirath/"
#define CAMP         (DOMAIN + "gcamp/")
#define GITH_NPC     (CAMP + "npc/")
#define GITH_ARM     (CAMP + "arm/")
#define GITH_WEP     (CAMP + "wep/")
#define DESERT       (DOMAIN + "desert/")
#define DES_NPC      (DESERT + "npc/")
#define SOUTH        (DESERT + "tyrsouth/")
#define TZ_MINTHOR   (DOMAIN + "tyr/minthor/")
#define TYR          (DOMAIN + "tyr/")
#define TYR_ARM      (TYR + "arm/")
#define TYR_WEP      (TYR + "wep/")
#define TYR_OBJ      (TYR + "obj/")
#define TYR_NPC      (TYR + "npc/")
#define TYR_JAIL     (TYR + "jail/")
#define TYR_STADIUM  (TYR + "stadium/")
#define TYR_PITS     (TYR + "slavpits/")
#define TYR_MARKET   (TYR + "market/")
#define TYR_SLAVE    (TYR + "slave/")
#define TYR_WARREN   (TYR + "warren/")
#define TYR_NOBLE    (TYR + "noble/")
#define TYR_MERCHANT (TYR + "merchant/")
#define TYR_CARAVAN  (TYR + "caravan/")
#define TYR_ZIG      (TYR + "zig/")
#define TYR_GATES    (TYR + "gates/")
#define TZ_CARAVAN   (TYR + "caravan/")
#define RIDGE_VALLEY (DOMAIN + "ridge/valley/")
#define PSION_ROOM   (DOMAIN + "ridge/psionicts/room/")
#define WILD_PASS    (DOMAIN + "wild/pass/")
#define WWORK        (DOMAIN + "tyr/school/")
#define MILITIA_ROOM (DOMAIN + "guilds/militia/room/")

#ifndef TO
#define TO           this_object()
#endif
#ifndef TP
#define TP           this_player()
#endif
#ifndef TPN
#define TPN          (this_player()->query_real_name())
#endif
#ifndef NF
#define NF           notify_fail
#endif
#ifndef HE_SHE
#define HE_SHE(x)    ((x)->query_pronoun())
#endif
#ifndef PO
#define PO           previous_object()
#endif
#ifndef HIS_HER
#define HIS_HER(x)   ((x)->query_possessive())
#endif
#ifndef HIM_HER
#define HIM_HER(x)   ((x)->query_objective())
#endif
#ifndef ENV
#define ENV(x)       environment(x)
#endif

#define INSIDE       add_prop(ROOM_I_INSIDE, 1);
#define OUTSIDE      add_prop(ROOM_I_INSIDE, 0);
#define ADD_SUN_ITEM add_item("sun", "The blazing sun hangs high overhead.\n");
#define ADD_ZIG_ITEM add_item(({"ziggurat", "zig"}), "The towering ziggurat looms in the distance.\n");

#endif
