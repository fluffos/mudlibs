#ifndef __MUDLIB__
#define __MUDLIB__

//  The base distribution mudlib name.  

#define MUDLIB_NAME                             "Lover story"
#define MUDLIB_VERSION_NUMBER   "5.0"
#define MUDLIB_VERSION			(MUDLIB_NAME + " " + MUDLIB_VERSION_NUMBER)

#define INTERMUD_MUD_NAME               "XLQY_FREECITY"
#define MUD_ADMIN                       "gamer@freecity.cnzju.net"
#define INTERMUD_NAME                   "仙侣情缘乱世站"
#define CHINESE_MUD_NAME                "仙侣情缘乱世站"
#define MUD_WEB                           "N.A"
#define MUDLIB_ENCODING                    "GB"

#endif

#define localhosts "202.114.14.228"
#define MUD_URL "202.114.14.228"
// mon 4/27/98 for "vote" command and the piggy room.
#define MAX_VOTES_PER_SITE   100
// maximum votes accepted for one site.
#define VOTER_SITE   0
// this defines what is one voting site. can either be 0 or 1.
// 0: use the first 3 fields of numerical IP as a site.
// 1: use the full 4 fileds of numerical IP as a site.

//#define GB_AND_BIG5
// define this to allow both GB and BIG5 players.
// undefine will only allow GB players.

#undef INTERMUD_ALL_MUD
// define this if want to connect with ALL muds.
// undef this if only want to connect with Chinese Muds.
// Chinese muds is defined as either their mudlib is ES2 or they
// have ENCODING field set.
#ifndef __MUDLIB__
#define __MUDLIB__

//  The base distribution mudlib name.  

#define MUDLIB_NAME				"A Journey to the West"
#define MUDLIB_VERSION_NUMBER	"1.0"
#define MUDLIB_VERSION			(MUDLIB_NAME + " " + MUDLIB_VERSION_NUMBER)

#define INTERMUD_MUD_NAME               "FREECITY"
#define MUD_ADMIN                       "gamer@freecity.cnzju.net"
#define INTERMUD_NAME                   "仙侣情缘乱世站"
#define CHINESE_MUD_NAME                "仙侣情缘乱世站"
#define MUD_WEB                           "N.A"
#define MUDLIB_ENCODING                    "GB"

#endif

// mon 4/27/98 for "vote" command and the piggy room.
#define MAX_VOTES_PER_SITE   100
// maximum votes accepted for one site.
#define VOTER_SITE   0
// this defines what is one voting site. can either be 0 or 1.
// 0: use the first 3 fields of numerical IP as a site.
// 1: use the full 4 fileds of numerical IP as a site.

#define GB_AND_BIG5
#define DAEMON                  "/std/cmd_m"
// define this to allow both GB and BIG5 players.
// undefine will only allow GB players.

#undef INTERMUD_ALL_MUD
// define this if want to connect with ALL muds.
// undef this if only want to connect with Chinese Muds.
// Chinese muds is defined as either their mudlib is ES2 or they
// have ENCODING field set.
