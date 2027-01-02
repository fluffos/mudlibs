#include "../defs.h"
#define ANTIDRO_OB "/d/Calia/walkers/stone/spells/antidro_obj"
#define ANTIDRO_DURATION 180
#define PHOTOSTEPSANOS_OB "/d/Calia/walkers/stone/spells/photostepsanos_obj"
#define GUNERO_OB "/d/Calia/walkers/stone/spells/gunero_ob"
#define STOIECHEIO_OB "/d/Calia/walkers/stone/spells/stoiecheio_ob"
#define STOIECHEIO_OBJ "_stoiecheio_object_"
#define STOIECHEIO_SH "/d/Calia/walkers/stone/spells/stoiecheio_sh"
#define TUPHLONO_OB "/d/Calia/walkers/stone/spells/tuphlono_obj"
#define ANATOME_OB "/d/Calia/walkers/stone/spells/anatome_obj"
#define STOIECHEIO_OB "/d/Calia/walkers/stone/spells/stoiecheio_ob"
#define STOIECHEIO_OBJ "_stoiecheio_object_"
#define STOIECHEIO_SH "/d/Calia/walkers/stone/spells/stoiecheio_sh"

#ifndef C_HE
#define C_HE   caster->query_pronoun()
#define C_HIS  caster->query_possessive()
#define C_HIM  caster->query_objective()
#endif
#ifndef TS_HE
#define TS_HE  targets[0]->query_pronoun()
#define TS_HIS targets[0]->query_possessive()
#define TS_HIM targets[0]->query_objective()
#endif
