/* wand.h standard include for the wand.c - By Gresolle 1993 */

//#ifndef WAND_H
//#define WAND_H

/* magic types */

#define WAND_EMPTY   0  /* the wand is out of charges */
#define WAND_POOF    WAND_EMPTY
#define WAND_HEAL    1  /* heal the target    */
#define WAND_SPECIAL 2  /* a special effect   */
#define WAND_SPELL   3  /* use a spell file   */
#define WAND_STAT    4  /* changes stat temporarily */
#define WAND_MANA    5

//#endif

