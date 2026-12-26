#ifndef _CATALOG_FLUFFOS_AUTO_H
#define _CATALOG_FLUFFOS_AUTO_H

/* FluffOS global include for the LDMud → FluffOS catalog overlay.
 * Original LDMud sources keep their own headers and are not compiled
 * on this driver. */

#define THISO this_object()
#define THISP this_player()
#define closure function
#ifndef __INT_MAX__
#define __INT_MAX__ 2147483647
#endif
#ifndef __HEART_BEAT_INTERVAL__
#define __HEART_BEAT_INTERVAL__ 2
#endif
#ifndef __MASTER_OBJECT__
#define __MASTER_OBJECT__ "/secure/master"
#endif

#endif
