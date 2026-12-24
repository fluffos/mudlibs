#ifndef __EXOS_DEFS_H__
#define __EXOS_DEFS_H__

#include "/include/defs.h"
#include "/players/saffrin/defs.h"

#ifndef ME
#define ME(x)		write(x)
#endif

#ifndef CLONE
#define CLONE(x)	clone_object(x)
#endif

#endif // __EXOS_DEFS_H__
