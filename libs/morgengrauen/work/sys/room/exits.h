// MorgenGrauen MUDlib
//
// room/exits.h -- exit specific defines
//
// $Id: exits.h 9477 2016-02-19 21:17:51Z Zesstra $

#ifndef __ROOM_EXITS_H__
#define __ROOM_EXITS_H__

// Properties

#define P_EXITS              "exits"
#define P_SPECIAL_EXITS      "special_exits"
#define P_HIDE_EXITS         "hide_exits"

#define P_BLOCK_MSG          "block_msg"

#endif // __ROOM_EXITS_H__

// Prototypes
#ifdef NEED_PROTOTYPES

#ifndef __ROOM_EXITS_H_PROTO__
#define __ROOM_EXITS_H_PROTO__

protected mapping _set_exits(mapping map_ldfied) ;
protected mapping _query_exits();
protected int _set_special_exits(mapping map_ldfied);
protected mapping _query_special_exits();
protected string _MakePath(string str);
void AddExit(mixed cmd, mixed dest);
protected void _AddExit(mixed cmd, mixed room,
                        string message);
void RemoveExit(mixed cmd);
void AddSpecialExit(mixed cmd, mixed functionname);
void RemoveSpecialExit(mixed cmd);
varargs string GetExits( object viewer );
int _normalfunction();

#endif // __ROOM_EXITS_H_PROTO__

#endif // NEED_PROTOTYPES
