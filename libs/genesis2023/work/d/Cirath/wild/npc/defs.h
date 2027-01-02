#ifndef __CIRATH_WILD_NPC_DEFS_H__
#define __CIRATH_WILD_NPC_DEFS_H__

#include "/d/Cirath/common/defs.h"

#ifndef WILD_WEP
#define WILD_WEP (DOMAIN + "wild/wep/")
#endif
#ifndef WILD_ARM
#define WILD_ARM (DOMAIN + "wild/arm/")
#endif
#ifndef HE_SHE
#define HE_SHE(x) ((x)->query_pronoun())
#endif

#endif
