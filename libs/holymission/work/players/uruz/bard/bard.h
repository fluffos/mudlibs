nosave object att;
#include "/players/saffrin/defs.h"
#ifndef ME
#define ME(x) tell_object(TP, x)
#endif

#define CHK_ATT();\
if((att=TP->query_attack()) && HERE(att,ENV(TP))) {\
ME("You are too preoccupied...\n");\
return 1;\
}

#define CHK_LVL(x);\
if(TPL<x) {\
ME("You are much too inexperienced for that!\n");\
return 1;\
}

#define CHK_SP(x);\
if(TPSP<x) {\
ME("You are too tired...\n");\
return 1;\
}

#define CHK_GHOST();\
if(TP->query_ghost()) {\
ME("That just is not possible...\n");\
return 1;\
}

#undef TPRSP
#define TPRSP(x) this_player()->restore_spell_points(x)
