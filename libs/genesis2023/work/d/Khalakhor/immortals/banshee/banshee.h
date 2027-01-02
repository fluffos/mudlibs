/* Misc toggle & debugging defines. */
#undef  UNDEAD_DEBUG

/* Path and filenames */
#define PATH          "/d/Khalakhor/immortals/banshee/"
#define FREEZE        (PATH + "banshee_freeze")
#define WAIL          (PATH + "banshee_wail")
#define DRAIN         (PATH + "banshee_drain")
#define PARALYSIS     PATH + "paralyzer"
#define FREEZER       PATH + "freezer"
#define BANSHEE_DEATH "immortals/banshee"

/* Defines for the banshee's wail special. */
#define PARALYZE_NAME "_banshee_paralyzer"
#define MIN_PEN_TOHIT 300
#define HIGH_DIS      150
#define MED_DIS       120
#define LOW_DIS       100
#define INSANE_COUNT  "_khal_live_i_insane_count"
#define INSANE_LIMIT  2

/* Defines for some stat/skill limits for the river exit */
#define MIN_SWIM      50  
#define MIN_WIS       80  
#ifdef MIN_INT
#undef MIN_INT
#endif
#define MIN_INT       70  
