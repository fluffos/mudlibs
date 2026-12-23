#ifndef __SAURON_DEFS_H__

#undef __SAURON_DEFS_H__
#define __SAURON_DEFS_H__

#pragma strict_types
#pragma save_types

#include <lw.h>

#undef PATH
#define PATH		"/players/sauron/"
#undef AREA
#define AREA		PATH+"area/"
#undef BIN
#define BIN             PATH+"bin/"		// Secure
#undef CLONE
#define CLONE		PATH+"clone/"
#undef DATA
#define DATA		PATH+"data/"
#undef ETC
#define ETC		PATH+"etc/"
#undef INCLUDE
#define INCLUDE		PATH+"include/"
#undef INHERIT
#define INHERIT		PATH+"inherit/"
#undef ROOMS
#define ROOMS		PATH+"room/"
#undef SEC
#define SEC		PATH+"secure/"		// Secure
#undef LOG
#define   LOG		SEC+"log/"
#undef SYS
#define   SYS		SEC+"sys/"
#undef WR
#define   WR		SEC+"workroom/"
#undef WRBIN
#define     WRBIN	WR+"bin/"

#undef WROOM
#define WROOM           "/players/sauron/workroom"
#undef ROOMINFO
#define ROOMINFO	"/room/roominfo"

#undef WRITE
#define WRITE(x)	writelw(x)
#undef NWRITE
#define NWRITE(x)	writelwnl(x)
#undef PRINTF
#define PRINTF(x)	writelw(sprintf(x))
#undef SAY
#define SAY(x)		say(lw(x))
#undef OTHERS
#define OTHERS(x,o)	say(lw(x),o)
#undef TELLO
#define TELLO(o,x)	tell_object(o,lw(x))
#undef TELLR
#define TELLR(o,x)	tell_room(o,lw(x))

#undef NF
#define NF(x)		notify_fail(lw(x))
#undef STD_FAIL
#define STD_FAIL	notify_fail(capitalize(query_verb()+" what?\n"))
#undef WIZINFO
#define WIZINFO(x)	if(TP->query_immortal())\
			  writelwnl("WizInfo: "+x)
#undef MEINFO
#define MEINFO(x)	if((string)TP->query_real_name()=="sauron")\
			  writelwnl("Info: "+x)

#undef TP
#define TP		this_player()
#undef TO
#define TO		this_object()
#undef PO
#define PO		previous_object()

#undef MOVE
#define MOVE		move_object
#undef TR
#define TR		transfer
#undef MOVEP
#define MOVEP		move_player
#undef MP
#define MP(o,x)		o->move_player(x)
#undef FO
#define FO		find_object
#undef CO
#define CO		clone_object
#undef DE
#define DE		destruct
#undef ENV
#define ENV		environment
#undef RPR
#define RPR		replace_program("/room/room")
#undef RP
#define RP		replace_program
#undef CAP
#define CAP		capitalize
#undef LOW
#define LOW		lower_case
#undef VERB
#define VERB		query_verb()
#undef ALL
#define ALL		all_inventory

#undef NAME
#define NAME(o)		(string)o->query_name()
#undef CNAME
#define CNAME(o)        (string)o->query_name()

#undef RNAME
#define RNAME(o)	(string)o->query_real_name()
#undef CRNAME
#define CRNAME(o)       (string)o->query_real_name(1)

#undef SNAME
#define SNAME(o)	(string)o->query_short_name()
#undef SHORT
#define SHORT(o)	(string)o->query_short()
#undef LONG
#define LONG(o)		(string)o->query_long()

#undef RACE
#define RACE(o)		o->query_race()

#undef MAXHP
#define MAXHP(o)	(int)o->query_max_hp()
#undef HP
#define HP(o)		(int)o->query_hp()
#undef MAXSP
#define MAXSP(o)	(int)o->query_max_sp()
#undef SP
#define SP(o)		(int)o->query_sp()
#undef ADDHP
#define ADDHP(o,x)	o->reduce_hit_point(-x)
#undef REDHP
#define REDHP(o,x)	o->reduce_hit_point(x)
#undef HITP
#define HITP(o,x)	o->hit_player(x)
#undef ADDSP
#define ADDSP(o,x)	o->restore_spell_points(x)
#undef REDSP
#define REDSP(o,x)	o->restore_spell_points(-x)

#undef STR
#define STR(o)		(int)o->query_str()
#undef RSTR
#define RSTR(o)		(int)o->query_r_stats(0)
#undef DEX
#define DEX(o)		(int)o->query_dex()
#undef RDEX
#define RDEX(o)		(int)o->query_r_stats(1)
#undef CON
#define CON(o)		(int)o->query_con()
#undef RCON
#define RCON(o)		(int)o->query_r_stats(2)
#undef INT
#define INT(o)		(int)o->query_int()
#undef RINT
#define RINT(o)		(int)o->query_r_stats(3)
#undef WIS
#define WIS(o)		(int)o->query_wis()
#undef RWIS
#define RWIS(o)		(int)o->query_r_stats(4)
#undef CHR
#define CHR(o)		(int)o->query_chr()
#undef RCHR
#define RCHR(o)		(int)o->query_r_stats(5)

#undef LEVEL
#define LEVEL(o)	(int)o->query_level()
#undef LEGLVL
#define LEGLVL(o)	(int)o->query_legend_level()
#undef TESTP
#define TESTP(o)	(string)o->query_testchar()
#undef APPR
#define APPR(o)		(int)o->query_immortal()
#undef NEW
#define NEW(o)		(int)o->query_newwiz()
#undef WIZ
#define WIZ(o)		(int)o->query_wizard()
#undef SENR
#define SENR(o)		(int)o->query_senior()
#undef LORD
#define LORD(o)		(int)o->query_lord()
#undef ARCH
#define ARCH(o)		(int)o->query_archwiz()

#undef INVIS
#define INVIS(o)	(int)o->query_invis()

#undef BUSY
#define BUSY(o)		(int)o->query_earmuff_level()

#undef GUILD
#define GUILD(o)	o->query_guild()

#undef GHOST
#define GHOST(o)	(int)o->query_ghost()

#undef SIZE
#define SIZE(o)		(int)o->query_size()

#undef WEIGHT
#define WEIGHT(o)	(int)o->query_weight()

#undef NPC
#define NPC(o)		(int)o->query_npc()

#undef ALIGN
#define ALIGN(o)	(int)o->query_alignment()
#undef ALSTR
#define ALSTR(o)	(string)o->query_al_string()

#undef RELGN
#define RELGN(o)	(string)o->query_religion()

#undef SEX
#define SEX(o)		(int)o->query_gender()
#undef HE
#define HE(o)		(string)o->query_pronoun()
#undef CHE
#define CHE(o)          (string)o->query_pronoun(1)
#undef HIM
#define HIM(o)		(string)o->query_objective()
#undef CHIM
#define CHIM(o)         (string)o->query_objective(1)
#undef HIS
#define HIS(o)		(string)o->query_possessive()
#undef CHIS
#define CHIS(o)         (string)o->query_possessive(1)
#undef HIMSELF
#define HIMSELF(o)	(string)o->query_objective()+"self"
#undef CHIMSELF
#define CHIMSELF(o)     (string)o->query_objective(1)+"self"

#undef MONEY
#define MONEY(o)	(int)o->query_money()
#undef ADDMONEY
#define ADDMONEY(o,x)	o->add_money(x)

#undef POISONED
#define POISONED(o)	(int)o->query_poisoned()
#undef ADDPSN
#define ADDPSN		add_poison

#undef XP
#define XP(o)		(int)o->query_exp()
#undef QXP
#define QXP		query_exp
#undef ADDXP
#define ADDXP		add_exp
#undef NEEDEDXP
#define NEEDEDXP(o)	(int)o->query_exp_next_level()

#undef ATTACK
#define ATTACK(o)	o->query_attack()
#undef AGGR
#define AGGR(o)		o->query_aggressive()
#undef ATTOK
#define ATTOK(o,p)	o->allowed_attack(p)
#undef CALM
#define CALM(o)		o->stop_fight()
#undef HUNTER
#define HUNTER(o)	o->query_hunter()
#undef HNAME
#define HNAME(o)	o->is_hunted_by()
#undef STOP
#define STOP(o)		o->stop_hunter(1)
#undef SWAPATT
#define SWAPATT(o,p)	o->change_attacker(p)
#undef RUN
#define RUN		run_away()

#undef WEAPON
#define WEAPON(o)	o->query_weapon()
#undef WIELDED
#define WIELDED(o)	o->query_wielded()
#undef QINFO
#define QINFO(o)	o->query_info()
#undef WC
#define WC(o)		(int)o->query_wc()
#undef AC
#define AC(o)		(int)o->query_ac()
#define 2HANDER(o)	o->query_two_handed()
#undef VALUE
#define VALUE(o)	o->query_value()

#undef MAX_LOG_SIZE
#define MAX_LOG_SIZE	50000

#endif // __SAURON_DEFS_H__
