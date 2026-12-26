#ifndef _CATALOG_FLUFFOS_AUTO_H
#define _CATALOG_FLUFFOS_AUTO_H

/* FluffOS global include for the SilberLand LDMud -> FluffOS catalog overlay.
 * Original LDMud sources keep their own headers and are not compiled
 * on this driver. */

#define THISO this_object()
#define THISP this_player()
#define __HOST_NAME__ "localhost"
#ifndef __MASTER_OBJECT__
#define __MASTER_OBJECT__ "/catalog/master"
#endif
#define closure function
#define status int

#endif
