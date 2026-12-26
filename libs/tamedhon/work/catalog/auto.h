#ifndef _CATALOG_FLUFFOS_AUTO_H
#define _CATALOG_FLUFFOS_AUTO_H

/* FluffOS global include for the Tamedhon LDMud -> FluffOS catalog overlay.
 * Original LDMud sources keep their own headers and are not compiled on
 * this driver. */

#define THISO this_object()
#define THISP this_player()
#define MUDNAME "Tamedhon"

#define __HOST_NAME__ "localhost"
#define __MASTER_OBJECT__ "/catalog/master"
#define closure function
#ifndef __INT_MAX__
#define __INT_MAX__ 2147483647
#endif

#endif
