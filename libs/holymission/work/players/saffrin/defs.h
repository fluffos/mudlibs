#include <lw.h>
#define AA add_action
#define ATTBY attacked_by
#define CALM stop_fight()
#define CAP capitalize
#define CLONE clone_object
#define CO call_out
#define CQN CAP(TPQN)
#define CRN CAP(TPRN)
#define DD dest_dir
#define DEST destruct
#define ENV environment
#define FIND find_object
#define FO find_other
#define FL find_living
#define FP find_player
#define GP add_money
#define HEAL heal_self
#define HERE present
#ifndef HIT
#define HIT hit_player
#endif
#define INVALL all_inventory
#define INVF first_inventory
#define INVN next_inventory
#define LC lower_case
#define ME write
#define MOVE move_object
#ifndef MP
#define MP move_player
#endif
#define NF notify_fail
#define PS add_poison
#define Q2HND query_two_handed()
#define QAGR query_aggressive()
#define QAL query_alignment()
#define QCON query_con()
#define QDEX query_dex()
#define QEL query_earmuff_level()
#define QGH query_ghost()
#define QGOD query_religion()
#define QGP query_money()
#define QGUILD query_guild()
#define QHP query_hp()
#define QINFO query_info()
#define QINT query_int()
#define QINV query_invis()
#ifndef QATT
#define QATT query_attack()
#endif
#ifndef QCHR
#define QCHR query_chr()
#endif
#ifndef QLLVL
#define QLLVL query_legend_level()
#endif
#define QLVL query_level()
#define QMHP query_max_hp()
#define QMSP query_max_sp()
#define QNAME query_name()
#define QNPC query_npc()
#define QOBJ query_objective()
#define QPOSS query_possessive()
#define QPRO query_pronoun()
#define QPSN query_poisoned()
#define QRACE query_race()
#define QRNAM query_real_name()
#define QSEX query_gender()
#define QSH query_short()
#define QSP query_sp()
#define QSTR query_str()
#define QSZ query_size()
#define QVAL query_value()
#define QWC query_wc()
#define QWEP query_weapon()
#define QWGT query_weight()
#define QWIELD query_wielded()
#define QWIS query_wis()
#define QWIZ query_immortal()
#define QXP query_exp
#define RAN random
#define RCO remove_call_out
#define REDHP reduce_hit_points
#define RHP restore_hit_points
#define RSP restore_spell_points
#define RUN run_away()
#define STOP stop_hunter(1)
#define STPWD stop_wielding
#define TELL tell_object
#define TELLRM tell_room
#define TO this_object()
#define TP this_player()
#define TPATT TP->QATT
#define TPCON TP->QCON
#define TPCHR TP->QCHR
#define TPD TP->QDEX
#define TPGUILD TP->query_real_guild()
#define TPHP TP->QHP
#define TPI TP->QINT
#define TPINV TP->QINV
#ifndef TPL
#define TPL TP->QLVL
#endif
#ifndef TPLL
#define TPLL TP->QLLVL
#endif
#define TPLVL TP->QLVL
#define TPMHP TP->QMHP
#define TPMSP TP->QMSP
#define TPMV TP->MP
#define TPQN TP->QNAME
#define TPOBJ TP->QOBJ
#define TPOSS TP->QPOSS
#define TPRN TP->QRNAM
#define TPRO TP->QPRO
#define TPRSP TP->RSP
#define TPS TP->QSTR
#define TPSEX TP->QSEX
#define TPSKL TP->get_skill
#ifndef TPSP
#define TPSP TP->QSP
#endif
#define TPW TP->QWIS
#ifndef TPWIZ
#define TPWIZ TP->QWIZ
#endif
#define WF write_file
#define WGT add_weight
#define XP add_exp
#define XX "/players/saffrin/"
#define PK "/players/saffrin/area/pk/"
#define HAM "/players/saffrin/area/hamlet/"
#define WINT "/players/saffrin/area/winter/"
#define TINK "/players/saffrin/area/tinker/"
#define AINE "/players/saffrin/area/aine/"
#define FAIRY "/players/saffrin/area/fairy/"
#define MOON "/players/saffrin/area/moon/"
#define TOWER "/players/saffrin/area/tower/"
#define MAGEHALL "/players/saffrin/guild/rooms/"
#define GUILD "/players/saffrin/guild/"
#define MNPC "/players/saffrin/guild/npc/"
#define MOBJ "/players/saffrin/guild/obj/"
#define SHER "/players/saffrin/sheriff/"

#define QM "/players/saffrin/area/hamlet/quest_master.lpc"
#define NUM_OF_ROOMS 4
#define SHAKE_ROOM "/players/saffrin/area/hamlet/room/shake"
#define SCRIPT_FN "/players/saffrin/area/hamlet/obj/script"

#ifndef GM
#define GM "guild/master"
#endif
#define BIN "/players/saffrin/guild/bin/"
#define SPELL "/players/saffrin/guild/bin/spells/"
#define HELP "/players/saffrin/guild/helpfiles/"
#ifndef CD
#define CD "sys/chatd"
#endif

#define BAND_TIME 1
#define BAND_RATE 3
