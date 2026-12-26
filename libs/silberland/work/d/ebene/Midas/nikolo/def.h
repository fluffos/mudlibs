#define MAGIERNAME "Midas"
#define GEBIET "nikolo"
#include "../../def.h"

#define AddGenderDetail(x, y, z)  \
  AddDetail( x, (: this_player()->QueryProp(P_GENDER) == FEMALE \
                   ? break_string(y) : break_string(z) :));


