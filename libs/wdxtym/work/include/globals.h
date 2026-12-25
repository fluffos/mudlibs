// globals.h
#include "ansi.h"
#include "zjmud.h"
#include "tomud.h"
//#pragma save_binary
#ifndef __SENSIBLE_MODIFIERS__
#else
#define private protected
#endif
// Important directories
#define BACKUP_DIR      "/backup/"
#define COMMAND_DIR     "/cmds/"
#define CONFIG_DIR      "/adm/etc/"
#define DATA_DIR	"/data/"
#define DUMP_DIR	"/dump/"
#define EVENT_DIR       "/adm/daemons/event/"
#define HELP_DIR	"/help/"
#define INC_DIR	 "/include/"
#define ITEM_DIR	DATA_DIR "item/"
#define LOG_DIR	 "/log/"
#define QUEST_DIR       "/adm/daemons/quest/"
#define	SHADOW_DIR	"/shadow/"
#define STORY_DIR       "/adm/daemons/story/"
#define TEMP_DIR	"/temp/"

// Daemons
#define AFK_D	 	"/adm/daemons/afkd"
#define ALIAS_D	 "/adm/daemons/aliasd"
#define WABAO_D	 "/adm/daemons/wabaod"

#define GIFT_D	   "/adm/daemons/giftd"
#define DAILY_D	    "/adm/daemons/daily"
#define BIWU_D		"/adm/daemons/biwud"
#define BAN_D	   "/adm/daemons/band"
#define JIHUO_D	   "/adm/daemons/jihuod"

#define WARS_D	   "/adm/daemons/warsd"
#define BACKUP_D	"/adm/daemons/backupd"
#define BANGHUI_D	"/adm/daemons/banghuid"

#define BOSSD_D	"/adm/daemons/bossdd"
#define BUILD_D	"/adm/daemons/buildd"
#define BUNCH_D	"/adm/daemons/bunchd"
#define CHANNEL_D       "/adm/daemons/channeld"
#define CHAR_D	  "/adm/daemons/chard"
#define CHINESE_D       "/adm/daemons/chinesed"
#define CLOSE_D	 "/adm/daemons/closed"
#define COMBAT_D	"/adm/daemons/combatd"
#define COMMAND_D       "/adm/daemons/commandd"
#define CONFIG_D	"/adm/daemons/configd"
#define CPU_D	   "/adm/daemons/cpud"
#define DBASE_D	 "/adm/daemons/dbased"
#define EMOTE_D	 "/adm/daemons/emoted"
#define EQUIPMENT_D	"/adm/daemons/equipmentd"
#define EVENT_D	 "/adm/daemons/eventd"
#define EXAMINE_D       "/adm/daemons/examined"
#define FAMILY_D	"/adm/daemons/familyd"
#define FINGER_D	"/adm/daemons/fingerd"
#define FTP_D	   "/adm/daemons/ftpd"
#define FUBEN_D	   "/adm/daemons/fubend"
#define IDENTIFY_D	"/adm/daemons/identifyd"
#define MEMBER_D	"/adm/daemons/memberd"
#define ULTRA_QUEST_D	"/adm/daemons/ultra_questd"
#define ULTRA_D	ULTRA_QUEST_D
#define VIP_D	   "/adm/daemons/vipd"
#define RANK_D	  "/adm/daemons/rankd"
#define INQUIRY_D       "/adm/daemons/inquiryd"
#define ITEM_D	  "/adm/daemons/itemd"
#define LEAGUE_D	"/adm/daemons/leagued"
#define LOGIN_D	 "/adm/daemons/logind"
#define MAIL_D		"/adm/daemons/maild"
#define MAP_D		"/adm/daemons/mapd"
#define MESSAGE_D	"/adm/daemons/network/messaged"
#define MERIDIAN_D	"/adm/daemons/meridiand"
#define MONEY_D	 "/adm/daemons/moneyd"
#define NAME_D	  "/adm/daemons/named"
#define NATURE_D	"/adm/daemons/natured"
#define NEWS_D	  "/adm/daemons/newsd"
#define NPC_D	   "/adm/daemons/npcd"
#define PIG_D	   "/adm/daemons/pigd"
#define PK_D	    "/adm/daemons/pkd"
#define PROFILE_D       "/adm/daemons/profiled"
#define QUEST_D	 	"/adm/daemons/questd"
#define QUESTH_D(x)             ("/quest/qhlist" + x)
#define QUESTS_D(x)             ("/quest/qslist" + x)
#define QUESTW_D(x)             ("/quest/qwlist" + x)
#define SECURITY_D      "/adm/daemons/securityd"
#define STORY_D	 	"/adm/daemons/storyd"
#define TOP_D	 	"/adm/daemons/topd"
#define UPDATE_D	"/adm/daemons/updated"
#define VERSION_D       "/adm/daemons/versiond"
#define VIRTUAL_D       "/adm/daemons/virtuald"
#define FARM_D       "/adm/daemons/farmd"
#define WEAPON_D	"/adm/daemons/weapond"
#define WEEKLY_D	"/adm/daemons/weeklyd"
#define SALE_D	"/adm/daemons/saled"
#define PAY_D	"/adm/daemons/payd"
#define PAYDD	"/adm/daemons/paydd"

#define MASTER_D	"/adm/daemons/masterd"
#define HONGBAO_D	"/adm/daemons/hongbaod"


#define CLASS_D(x)      ("/kungfu/class/" + x)
#define CONDITION_D(x)  ("/kungfu/condition/" + x)
#define SKILL_D(x)      ("/kungfu/skill/" + x)
#define SPECIAL_D(x)    ("/kungfu/special/" + x)

// Clonable/Non-inheritable Standard Objects
#define CASH_OB	 "/clone/money/cash"
#define COIN_OB	 "/clone/money/coin"
#define CORPSE_OB       "/clone/misc/corpse"
#define GOLD_OB	 "/clone/money/gold"
#define LOGIN_OB	"/clone/user/login"
#define MASTER_OB       "/adm/single/master"
#define MAILBOX_OB      "/clone/misc/mailbox"
#define SILVER_OB       "/clone/money/silver"
#define SIMUL_EFUN_OB   "/adm/single/simul_efun"
#define TEMP_OB	 "/clone/misc/temp"
#define USER_OB	 "/clone/user/user"
#define VOID_OB	 "/clone/misc/void"
#define BAIBAO_OB	"/clone/misc/baibao"

// Inheritable Standard Objects
#define BANK	    "/inherit/room/bank"
#define BUILD_ROOM      "/inherit/room/buildroom"
#define BULLETIN_BOARD  "/inherit/misc/bboard"
#define CHALLENGER      "/inherit/char/challenger"
#define CHARACTER       "/inherit/char/char"
#define COMBINED_ITEM   "/inherit/item/combined"
#define EQUIP	   "/inherit/misc/equip"
#define FIGHTER	 "/inherit/char/fighter"
#define FORCE	   "/inherit/skill/force"
#define HOCKSHOP	"/inherit/room/hockshop"
#define ILLNESS	 "/inherit/condition/illness"
#define ITEM	    "/inherit/item/item"
#define KNOWER	  "/inherit/char/knower"
#define LIQUID	  "/inherit/food/liquid"
#define MONEY	   "/inherit/item/money"
#define NPC	     "/inherit/char/npc"
#define	PIG_ROOM	"/inherit/room/pigroom"
#define PILL	    "/inherit/medicine/pill"
#define POISON	  "/inherit/condition/poison"
#define POISON_INSECT   "/inherit/char/insect"
#define POWDER	  "/inherit/medicine/powder"
#define PRIVATE_ROOM    "/inherit/room/privateroom"
#define ROOM	    "/inherit/room/room"
#define SHAOLIN_SKILL   "/inherit/skill/shaolin"
#define SKILL	   "/inherit/skill/skill"
#define SNAKE	   "/inherit/char/snake"
#define COMBINED_ITEM_BANG   "/inherit/item/combined_bang"

#define F_GEMS			"/feature/gems.lpc"
#define S_ARMOR		"/inherit/gems/armor"
#define S_BOOTS		"/inherit/gems/boots"
#define S_HEAD		"/inherit/gems/head"
#define S_NECK		"/inherit/gems/neck"
#define S_SHIELD	"/inherit/gems/shield"
#define S_SURCOAT	"/inherit/gems/surcoat"
#define S_WAIST		"/inherit/gems/waist"
#define S_WRISTS	"/inherit/gems/wrists"
#define S_PANTS		"/inherit/gems/pants"
#define S_HAND		"/inherit/gems/hand.lpc"
#define S_WEAPON		"/inherit/gems/weapon.lpc"
#define S_ROBE			"/inherit/gems/robe.lpc"
#define S_RING			"/inherit/gems/ring.lpc"
#define S_FABAO		"/inherit/gems/fabao"
#define S_CHIBANG		"/inherit/gems/chibang"
#define S_SHOUHUAN		"/inherit/gems/shouhuan"
// User IDs
#define ROOT_UID	"Root"
#define BACKBONE_UID    "Backbone"

// Features
#define F_ACTION	"/feature/action.lpc"
#define F_ALIAS	 "/feature/alias.lpc"
#define F_APPRENTICE    "/feature/apprentice.lpc"
#define F_ATTACK	"/feature/attack.lpc"
#define F_ATTRIBUTE     "/feature/attribute.lpc"
#define F_AUTOLOAD      "/feature/autoload.lpc"
#define F_BANKER	"/feature/banker.lpc"
#define F_CLEAN_UP      "/feature/clean_up.lpc"
#define F_COAGENT       "/feature/coagent.lpc"
#define F_COMMAND       "/feature/command.lpc"
#define F_CONDITION     "/feature/condition.lpc"
#define F_CUTABLE       "/feature/cutable.lpc"
#define F_DAMAGE	"/feature/damage.lpc"
#define F_DBASE	 "/feature/dbase.lpc"
#define F_DEALER	"/feature/dealer.lpc"
#define F_EDIT	  "/feature/edit.lpc"
#define F_EQUIP	 "/feature/equip.lpc"
#define F_FINANCE       "/feature/finance.lpc"
#define F_FOOD	  "/feature/food.lpc"
#define F_GUARDER       "/feature/guarder.lpc"
#define F_ITEMMAKE      "/feature/itemmake.lpc"
#define F_LIQUID	"/feature/liquid.lpc"
#define F_MASTER	"/feature/master.lpc"
#define F_MESSAGE       "/feature/message.lpc"
#define F_MORE	  "/feature/more.lpc"
#define F_MOVE	  "/feature/move.lpc"
#define F_NAME	  "/feature/name.lpc"
#define F_NOCLONE       "/feature/noclone.lpc"
#define F_OBSAVE	"/feature/obsave.lpc"
#define F_PUNISHER      "/feature/punisher.lpc"
#define F_QUESTER       "/feature/quester.lpc"
#define F_SAVE	  "/feature/save.lpc"
#define F_SHADOW	"/feature/shadow.lpc"
#define	F_SILENTDEST	"/feature/silentdest.lpc"
#define F_SKILL	 "/feature/skill.lpc"
#define F_SSERVER       "/feature/sserver.lpc"
#define F_TEAM	  "/feature/team.lpc"
#define F_TRANSPORT     "/feature/transport.lpc"
#define F_TREEMAP       "/feature/treemap.lpc"
#define F_VENDOR	"/feature/dealer.lpc"
#define F_UNIQUE	"/feature/unique.lpc"
#define F_LEVEL	"/feature/level.lpc"
#define F_SUIT		"/feature/suit.lpc"	   //套装
#define F_LEVELL	"/feature/levell.lpc"

//
#define SKILL_MODEL_UNARMED    "/clone/meskill/skill_model_unarmed.h"
#define SKILL_MODEL_WEAPON     "/clone/meskill/skill_model_weapon.h"
#define SKILL_MODEL_DEFAULT    "/clone/meskill/skill_model_default.h"

// music instructment
#define F_XIAO	  "/inherit/misc/_xiao.lpc"

// Others

// Profiling switches
//
// If you changed any of these defines, you'll need reboot to make it 
// in effect.

// Install information
#define INSTALL_COMBAT_TEST     1
#define BOSS                     "/inherit/char/boss"
#define DEMONROOM                "/inherit/room/demonroom"
#define BH_NPC                   "/inherit/char/bh_npc"
#define RING                     "/inherit/weapon/ring"
#define SPECIAL_ATTACK 3
#define BUSY_MESSAGE "你现在忙得很，无法做任何事情。\n"
#define BUFF_STR "buff/attr/str"
#define XYWAR_D "/u/lonely/xyward"
#define SCHEDULE_D "/adm/daemons/scheduled"
#define ACTION_D   "/adm/daemons/actiond"
#define TIME_D     "/adm/daemons/timed"
#define MAZE_D     "/adm/daemons/mazed"
#define WAR_D      "/adm/daemons/ward"
#define VRM_SERVER "/adm/daemons/vrm_server"

#define PLANTVEG_D "/adm/daemons/plantvegd"
#define HOUSE_D "/u/lonely/syzfhouse/adm/daemons/housed"
#define MYGIFT_D "/u/lonely/skybook/mygiftd"
#define BINGQI_D(x) ("/clone/weapon/" + x)

#undef PROFILE_COMMANDS
#define ABILITY_D "/adm/daemons/abilityd"
