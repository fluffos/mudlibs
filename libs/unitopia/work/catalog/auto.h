#ifndef _CATALOG_FLUFFOS_AUTO_H
#define _CATALOG_FLUFFOS_AUTO_H

/* FluffOS global include for the UNItopia LDMud -> FluffOS catalog overlay.
 * Original LDMud sources keep their own headers and are not compiled
 * on this driver. */

#define THISO this_object()
#define THISP this_player()

#define __MASTER_OBJECT__ "/catalog/master"
#define closure function
#define status int
#ifndef __INT_MAX__
#define __INT_MAX__ 2147483647
#endif
#ifndef __MAX_EVAL_COST__
#define __MAX_EVAL_COST__ 30000000
#endif

#endif
