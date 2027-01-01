/*
 * Local definitions for /d/Cirath/events/castledoom/
 */

#ifndef CASTLEDOOM_DEFS_H
#define CASTLEDOOM_DEFS_H

#include <stdproperties.h>

#define CASTLEDOOM "/d/Cirath/events/castledoom/"
#define COURT      (CASTLEDOOM + "court/")
#define HALL       (CASTLEDOOM + "hall/")
#define SPECIAL    (CASTLEDOOM + "special/")
#define TOWERS     (CASTLEDOOM + "towers/")
#define WALK       (CASTLEDOOM + "walk/")
#define GATE       (CASTLEDOOM + "gate/")
#define DUNGEON    (CASTLEDOOM + "dungeon/")

#define INSIDE     add_prop(ROOM_I_INSIDE, 1);
#define OUTSIDE    add_prop(ROOM_I_INSIDE, 0);

#endif
