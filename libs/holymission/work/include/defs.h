#ifndef __DEFS_H__

#undef __DEFS_H__
#define __DEFS_H__

#undef NEWLEVELSYSTEM

#ifndef TP
#undef TP
#define TP		this_player()
#endif
#undef TPN
#define TPN		this_player()->query_name()
#undef TPL
#define TPL		this_player()->query_level()
#undef TPSP
#define TPSP		this_player()->query_sp()
#undef TPWIZ
#define TPWIZ		this_player()->query_immortal()
#undef TI
#define TI		this_interactive()
#undef TO
#define TO		this_object()
#undef PO
#define PO		previous_object()
#undef MASTER
#define MASTER		master_object()
#undef SIMUL
#define SIMUL		simul_efun_ob()

#undef NAME
#define NAME		query_name()
#undef RNAME
#define RNAME		query_real_name()
#undef CRNAME
#define CRNAME		query_real_name(1)
#undef TNAME
#define TNAME		query_name_true()
#undef SNAME
#define SNAME		query_short_name()
#undef SHORT
#define SHORT		short()
#undef POS
#define POS		query_possessive()
#undef PRO
#define PRO		query_pronoun()
#undef OBJ
#define OBJ		query_objective()
#undef IMM
#define IMM		query_immortal()
#undef TESTP
#define TESTP		query_testchar()
#undef CAP
#define CAP		capitalize
#undef LOW
#define LOW		lower_case

#undef STR
#define STR		query_str()
#undef INT
#define INT		query_int()
#undef WIS
#define WIS		query_wis()
#undef DEX
#define DEX		query_dex()
#undef CON
#define CON		query_con()
#undef CHA
#define CHA		query_chr()
#undef LEVEL
#define LEVEL		query_level()
#undef INVIS
#define INVIS		query_invis()
#undef ALIGN
#define ALIGN		TP->query_alignment()
#undef HP
#define HP		query_hp()
#undef MAXHP
#define MAXHP		query_max_hp()
#undef SP
#define SP		query_sp()
#undef MAXSP
#define MAXSP		query_max_sp()
#undef QOBJ
#define QOBJ		query_objective()
#undef QHP
#define QHP		query_hp()
#undef QSZ
#define QSZ		query_size()
#undef INV
#define INV		query_invis()
#undef ATTACK
#define ATTACK		query_attack()
#undef RGUILD
#define RGUILD		query_real_guild()
#undef LLEVEL
#define LLEVEL		query_legend_level()
#undef TESTC
#define TESTC		query_testchar()
#undef ENV
#define ENV		environment
#undef ALL
#define ALL		all_inventory

#ifndef TELL
#undef TELL
#define TELL		tell_object
#endif
#undef TELLR
#define TELLR		tell_room
#undef MOVE
#define MOVE		move_object
#undef MOVEP
#define MOVEP		move_player
#undef MP
#define MP		this_player()->move_player

#undef ADDHP
#define ADDHP(x)	reduce_hit_point(-(x))
#undef ADDSP
#define ADDSP(x)	restore_spell_points(x)
#undef HIT
#define HIT(x)		hit_player(x)
#undef HITP
#define HITP(x, y)	hit_player(x, y)

#ifndef CD
#undef CD
#define CD		"/sys/chatd"
#endif
#ifndef GM
#undef GM
#define GM		"/guild/master"
#endif
#undef QR
#define QR		"/room/quest_room"
#undef RM
#define RM		"/race/master"
#undef RLM
#define RLM		"/religion/master"
#undef SM
#define SM		"/obj/skill_master"
#undef SPELL_MASTER
#define SPELL_MASTER	"/spells/master"   
#undef ABILITY_MASTER
#define ABILITY_MASTER	"/abilities/master"
#undef SOCIAL_MASTER
#define SOCIAL_MASTER	"/masters/feelings"
#undef SKILL_MASTER
#define SKILL_MASTER	"/masters/skills"  

#include "/include/lw.h"

#endif // __DEFS_H__
