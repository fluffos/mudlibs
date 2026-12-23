#undef PATH
#define PATH       "/players/mangla/"
#undef ROOM
#define ROOM       PATH + "rooms/"
#undef OBJS
#define OBJS       PATH + "objects/"
#undef MNST
#define MNST       PATH + "monsters/"
#undef WEAP
#define WEAP       PATH + "weapons/"
#undef ARMR
#define ARMR       PATH + "armour/"
#undef UNDER
#define UNDER      ROOM + "underdark/"
#undef NEW
#define NEW        "/players/mangla/rooms/newbie/"
#undef GUILD
#define GUILD      PATH + "guild/"
#undef BIN
#define BIN        GUILD + "bin/"
#undef SPELL
#define SPELL      GUILD + "spells/"
#undef TESTING
#define TESTING    "/players/mangla/guild/testing/"


#undef TP
#define TP         this_player()
#undef TO
#define TO         this_object()
#undef PO
#define PO         previous_object()
#undef NAME
#define NAME       query_name()
#undef RNAME
#define RNAME      query_real_name()
#undef SNAME
#define SNAME      query_short_name()
#undef SHORT
#define SHORT      short()
#undef POS
#define POS        query_possessive()
#undef PRO
#define PRO        query_pronoun()
#undef OBJ
#define OBJ        query_objective()
#undef CAP
#define CAP        capitalize
#undef LOW
#define LOW        lower_case
#undef LC
#define LC         lower_case
#undef MO
#define MO         move_object

#undef STR
#define STR        query_str()
#undef INT
#define INT        query_int()
#undef WIS
#define WIS        query_wis()
#undef DEX
#define DEX        query_dex()
#undef CON
#define CON        query_con()
#undef CHA
#define CHA        query_chr()
#undef LEVEL
#define LEVEL      query_level()
#undef ALIGN
#define ALIGN      TP->query_alignment()
#undef SP
#define SP         query_sp()
#undef MAXSP
#define MAXSP      query_max_sp()
#undef HP
#define HP         query_hp()
#undef MAXHP
#define MAXHP      query_max_hp()
#undef ENV
#define ENV        environment
#undef ALL
#define ALL        all_inventory

#undef TELL
#define TELL       tell_object
#undef TELLR
#define TELLR      tell_room
#undef MOVE
#define MOVE       move_object
#undef MOVEP
#define MOVEP      move_player
#undef TPL
#define TPL        TP->LEVEL

#undef ADDHP
#define ADDHP(x)   reduce_hit_point(-(x))
#undef ADDSP
#define ADDSP(x)   restore_spell_points(x)
#undef HIT
#define HIT(x)     hit_player(x)
#undef HITP
#define HITP(x, y) hit_player(x, y)

#undef MP
#define MP         TP->MOVEP
#undef GM
#define GM "guild/master"
#undef CD
#define CD "sys/chatd"

#include "/players/mangla/mentor/ansi.h"
