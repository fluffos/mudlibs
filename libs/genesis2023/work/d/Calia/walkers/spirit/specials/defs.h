
#include "../defs.h"
#define WORSHIPPER_GUILD "Elemental Worshippers of Calia"
#define SPIRIT_HEADER "/d/Calia/walkers/spirit/specials/spiritwalker.h"
#define SPIRIT_OBJECTS "/d/Calia/walkers/spirit/objects/"
#define WOR_LANGUAGE "/d/Calia/walkers/specials/wlang.h"
#ifndef CAP
#define CAP(x) capitalize(x)
#endif
#ifndef ENV
#define ENV(x) environment(x)
#endif
#ifndef IS_WORSHIP
#define IS_WORSHIP(x) ((x)->query_guild_name_lay() == WORSHIPPER_GUILD)
#endif
#ifndef IS_WALKER
#define IS_WALKER(x) ((x)->query_skill(SS_WALKER_CHOSEN))
#endif
