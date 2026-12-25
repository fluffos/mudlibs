#ifndef __SPEC_H__
#define __SPEC_H__

int together(object me, object target) {
  if (!objectp(me) || !objectp(target)) return 0;
  return environment(me) == environment(target);
}

#endif
