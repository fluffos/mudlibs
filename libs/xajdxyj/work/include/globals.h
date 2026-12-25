// 神话世界·西游记·版本４．５０
/* <SecCrypt CPL V3R05> */

//
// file: globals.h
//
// This file is #included in all objects automatically by the driver.
// (See config file of driver)

// Directories

#define COMMAND_DIR    "/cmds/"
#define CONFIG_DIR     "/adm/etc/"
#define DATA_DIR       "/data/"
#define HELP_DIR       "/doc/"
#define LOG_DIR        "/log/"

// Daemons

#define ALIAS_D        "/adm/daemons/aliasd"
#define CHANNEL_D      "/adm/daemons/channeld"
#define CHAR_D         "/adm/daemons/chard"
#define CHINESE_D      "/adm/daemons/chinesed"
#define COMBAT_D       "/adm/daemons/combatd"
#define COMMAND_D      "/adm/daemons/cmd_d"
#define CONVERT_D      "/adm/daemons/convertd"
#define EMOTE_D        "/adm/daemons/emoted"
#define FINGER_D       "/adm/daemons/fingerd"
#define INQUIRY_D      "/adm/daemons/inquiryd"
#define LOGIN_D        "/adm/daemons/logind"
// mon@xiyouji 10/19/98
#define MISC_D		        "/adm/daemons/miscd"
#define AUTOREBOOT_D    "/adm/daemons/autorebootd"

// added by snowcat 6/20/1997
#define MONITOR_D      "/adm/daemons/monitord"
#define NATURE_D       "/adm/daemons/natured"
#define PROFILE_D      "/adm/daemons/profiled"
#define RANK_D         "/adm/daemons/rankd"
#define SECURITY_D     "/adm/daemons/securityd"
#define SPELL_D        "/adm/daemons/spelld"
#define UPDATE_D       "/adm/daemons/updated"
#define VIRTUAL_D      "/adm/daemons/virtuald"
#define WEAPON_D       "/adm/daemons/weapond"
#define BAN_D          "/adm/daemons/band.lpc"
// added by FoF (10/29/1999)
#define PAIMING_D      "/adm/daemons/paimingd"
#define TIME_D         "/adm/daemons/timed"
#define IP_USAGE_D     "/adm/daemons/ip_usaged"
#define USAGE_D        "/adm/daemons/usaged"
#define CONTROL_CENTER "/d/wiz/control_center"
#define TASK_D      "/adm/daemons/randomtaskd.lpc" //by moonsky

// Auxil Daemons

#define MONEY_D        "/adm/auxil/moneyd"
#define PIG_D          "/adm/auxil/pigd"

#define QUEST_D(x)     ("/daemon/quest/qlist" + x)
#define CLASS_D(x)     ("/daemon/class/" + x)
#define SKILL_D(x)     ("/daemon/skill/" + x)
#define CONDITION_D(x) ("/daemon/condition/" + x)

// Clonable/Non-inheritable Standard Objects

#define COIN_OB        "/obj/money/coin"
#define CORPSE_OB      "/obj/corpse"
#define GOLD_OB        "/obj/money/gold"
#define LOGIN_OB       "/obj/login"
#define MASTER_OB      "/adm/obj/master"
#define MAILBOX_OB     "/obj/mailbox"
#define SILVER_OB      "/obj/money/silver"
#define SIMUL_EFUN_OB  "/adm/obj/simul_efun"
#define THCASH_OB      "/obj/money/thousand-cash"
#define TECASH_OB      "/obj/money/tenthousand-cash"
#define USER_OB        "/obj/user"
#define VOID_OB        "/obj/void"

// Inheritable Standard Objects

#define BANK           "/std/room/bank"
#define BULLETIN_BOARD "/std/bboard"
#define BBS_BOARD      "/std/bbsboard"
#define CHARACTER      "/std/char"
#define CLASS_GUILD    "/std/room/class_guild"
#define COMBINED_ITEM  "/std/item/combined"
#define EQUIP          "/std/equip"
#define FORCE          "/std/force"
#define HOCKSHOP       "/std/room/hockshop"
#define ITEM           "/std/item"
#define LIQUID         "/std/liquid"
#define MONEY          "/std/money"
#define NPC            "/std/char/npc"
#define NPC_SAVE       "/std/char/npcsave"
#define QUEST          "/std/quest"
#define POWDER         "/std/medicine/powder"
#define ROOM           "/std/room"
#define SKILL          "/std/skill"
#define SSERVER        "/std/sserver"
#define F_SSERVER SSERVER

// User IDs

#define ROOT_UID       "Root"
#define BACKBONE_UID   "Backbone"

// Features

#define F_ACTION       "/feature/action.lpc"
#define F_ALIAS        "/feature/alias.lpc"
#define F_APPRENTICE   "/feature/apprentice.lpc"
#define F_ATTACK       "/feature/attack.lpc"
#define F_ATTRIBUTE    "/feature/attribute.lpc"
#define F_AUTOLOAD     "/feature/autoload.lpc"
#define F_BANKOWNER    "/feature/bankowner.lpc"
#define F_BANKPAWNOWNER "/feature/bankpawnowner.lpc"
#define F_CLEAN_UP     "/feature/clean_up.lpc"
#define F_COMMAND      "/feature/command.lpc"
#define F_CONDITION    "/feature/condition.lpc"
#define F_DAMAGE       "/feature/damage.lpc"
#define F_DEALER       "/feature/dealer.lpc"
#define F_DBASE        "/feature/dbase.lpc"
#define F_EDIT         "/feature/edit.lpc"
#define F_ENCODING     "/feature/encoding.lpc"
#define F_EQUIP        "/feature/equip.lpc"
#define F_FINANCE      "/feature/finance.lpc"
#define F_FOOD         "/feature/food.lpc"
#define F_LIQUID       "/feature/liquid.lpc"
#define F_MASTER       "/std/char/master.lpc"
#define F_MESSAGE      "/feature/message.lpc"
#define F_MORE         "/feature/more.lpc"
#define F_MOVE         "/feature/move.lpc"
#define F_NAME         "/feature/name.lpc"
#define F_ONEOWNER     "/feature/oneowner.lpc"
#define F_PAWN         "/feature/pawn.lpc"
#define F_PAWNOWNER    "/feature/pawnowner.lpc"
#define F_QUEST        "/feature/quest.lpc"
#define F_SAVE         "/feature/save.lpc"
#define F_BACKUP       "/feature/backup.lpc"
#define F_SKILL        "/feature/skill.lpc"
#define F_TEAM         "/feature/team.lpc"
#define F_TREEMAP      "/feature/treemap.lpc"
#define F_UNIQUE       "/feature/unique.lpc"
#define F_VENDOR       "/feature/vendor.lpc"
#define F_VENDOR_SALE  "/feature/vendor_sale.lpc"
#define F_VI           "/feature/vi.lpc"
#define SKILL_MODEL_UNARMED    "/meskill/skill_model_unarmed.lpc"
#define SKILL_MODEL_WEAPON     "/meskill/skill_model_weapon.lpc"
#define SKILL_MODEL_DEFAULT    "/meskill/skill_model_default.lpc"

// Profiling switches
//
// If you changed any of these defines, you'll need reboot to make it
// in effect.

#define PROFILE_COMMANDS
#define UNARMED                  "/std/weapon/unarmed"
#undef PROFILE_COMMANDS
