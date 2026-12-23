#include <mudlib.h>

#define MONK       "/d/monk/"
#define SAULIN     "/d/eastland/saulin_temple/"

#define MONK_GUILD       "/u/s/sage/guild/guild"
//#define MONK_GUILD      "/d/monk/guild"
#define GUILD_TOKEN     "/d/monk/monk_book"
#define GUILD_LOCATION   "/u/s/sage/guild/killer_guild"
//#define GUILD_LOCATION  "/d/monk/guild/monk_guild"
#define GUILD_DATA      "/d/monk/doc/"

#undef GUILD_MASTER
#define GUILD_MASTER   ({ "shan chi", "玄慈神僧" })
#define MONK_GONFU     ({ "heal-cycle", "fist-technic", "martial-art", })

#define ALLOWED_MATERIAL  ({ "cloth", "stone", "leather", "wood", })
#define SECOND_MATERIAL   ({ "element", })

#define MAX_GONFU_LEVEL      35
#define MAX_GONFU_EXP     400000
