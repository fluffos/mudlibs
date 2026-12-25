#ifndef __COND_H__
#define __COND_H__

mapping my_cond = ([]);

int test_zouhuorumo(object me) {
  if (!objectp(me)) return 0;
  return (int)me->query_condition("zouhuorumo") > 0;
}

int zhongdu(object me) {
  mapping c;
  if (!objectp(me)) return 0;
  c = me->query_condition();
  if (!mapp(c) || !sizeof(c)) return 0;
  my_cond = c;
  return 1;
}

int can_convert(object me) {
  return zhongdu(me);
}

#endif
