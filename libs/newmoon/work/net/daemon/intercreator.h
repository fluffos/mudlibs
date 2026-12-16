#define INTERCREATOR_SERVER "NewMoon"
#define IN_CREATOR "/net/daemon/in_intercreator"
#ifdef DEBUG
#define TP(STR) tell_object(find_player("pinkfish"), STR)
#else
#define TP(STR)
#endif
