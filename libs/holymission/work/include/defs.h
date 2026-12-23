#ifndef __DEFS_H__

#define __DEFS_H__

#undef NEWLEVELSYSTEM

#ifndef TP
#define TP		this_player()
#endif
#undef TPN
#define TPN		this_player()->query_name()
#undef TPL
#define TPL		this_player()->query_level()
#define TPSP		this_player()->query_sp()
#define TPWIZ		this_player()->query_immortal()
#define TI		this_interactive()
#define TO		this_object()
#define PO		previous_object()
#define MASTER		master_object()
#define SIMUL		simul_efun_ob()

#define NAME		query_name()
#define RNAME		query_real_name()
#define CRNAME		query_real_name(1)
#define TNAME		query_name_true()
#define SNAME		query_short_name()
#define SHORT		short()
#define POS		query_possessive()
#define PRO		query_pronoun()
#define OBJ		query_objective()
#define IMM		query_immortal()
#define TESTP		query_testchar()
#define CAP		capitalize
#define LOW		lower_case

#define STR		query_str()
#define INT		query_int()
#define WIS		query_wis()
#define DEX		query_dex()
#define CON		query_con()
#define CHA		query_chr()
#define LEVEL		query_level()
#define INVIS		query_invis()
#define ALIGN		TP->query_alignment()
#define HP		query_hp()
#define MAXHP		query_max_hp()
#define SP		query_sp()
#define MAXSP		query_max_sp()
#define QOBJ		query_objective()
#define QHP		query_hp()
#define QSZ		query_size()
#define INV		query_invis()
#define ATTACK		query_attack()
#define RGUILD		query_real_guild()
#define LLEVEL		query_legend_level()
#define TESTC		query_testchar()
#undef ENV
#define ENV		environment
#define ALL		all_inventory

#ifndef TELL
#define TELL		tell_object
#endif
#define TELLR		tell_room
#define MOVE		move_object
#define MOVEP		move_player
#define MP		this_player()->move_player

#define ADDHP(x)	reduce_hit_point(-(x))
#define ADDSP(x)	restore_spell_points(x)
#define HIT(x)		hit_player(x)
#define HITP(x, y)	hit_player(x, y)

#ifndef CD
#define CD		"/sys/chatd"
#endif
#ifndef GM
#define GM		"/guild/master"
#endif
#define QR		"/room/quest_room"
#define RM		"/race/master"
#define RLM		"/religion/master"
#define SM		"/obj/skill_master"
#define SPELL_MASTER	"/spells/master"   
#define ABILITY_MASTER	"/abilities/master"
#define SOCIAL_MASTER	"/masters/feelings"
#define SKILL_MASTER	"/masters/skills"  

#include "/include/lw.h"

#endif // __DEFS_H__
