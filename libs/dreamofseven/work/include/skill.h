// skill.h
#ifndef __SKILL__
#define __SKILL__

#ifndef SKILL_MAX_POINT
#define SKILL_MAX_POINT 100
#endif

string query_skill_mapped(string skill);
varargs void map_skill(string skill, string mapped_to);
varargs int query_skill(string skill, int raw);
varargs void improve_skill(string skill, int amount, int weak_mode);

#endif
