/* Spellweaver guild header file */
/* Farlong, 8 April 1994 */
/* Updated 940703, Gunther */

#ifndef _SW_HEADER_
#define _SW_HEADER_


#define SWG	"/d/Rhovanion/common/rhun/sw/guild/"
#define SWS	"/d/Rhovanion/common/rhun/sw/s_s/"
#define SHADOW_O SWS+"sw_sh_o"
#define SHADOW_L SWS+"sw_sh_l"
#define GTO "occupational"
#define GTL "layman"
#define GUILD_STYLE "magic"
#define GUILD_NAME "Spellweavers"
#define GMFILE "/d/Rhovanion/common/rhun/sw/s_s/guildmasters.sav"
#ifndef TPOS
#define TPOS (this_player()->query_possessive())
#endif

#endif

