
#include "../defs.h"
#define AERNERO_OB "/d/Calia/walkers/wind/spells/aernero_ob"
#define BLIND_OBJ "/d/Calia/walkers/wind/spells/tuphlono_obj"
#define INVIS_OBJ "/d/Calia/walkers/wind/spells/photostepsanos_obj"
#define STOIECHEIO_OB "/d/Calia/walkers/wind/spells/stoiecheio_ob"
#define STOIECHEIO_SH "/d/Calia/walkers/wind/spells/stoiecheio_sh"
#define ANTIDROAERA_OB "/d/Calia/walkers/wind/spells/antidroaera_obj"
#define PICHNO_OB "/d/Calia/walkers/wind/spells/pichno_obj"
#define PICHNO_DURATION 180
#define OCHETOS_ARM "/d/Calia/walkers/wind/spells/ochetos_arm"
#define OCHETOS_OBJ "_ochetos_arm_"
#define NUCHTA_OB "/d/Calia/walkers/wind/spells/nuchta_obj"
#define DIARROAE_OB "/d/Calia/walkers/wind/spells/diarroae_obj"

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