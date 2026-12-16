/*
#define ANSI(p) sprintf("%c["+(p)+"m", 27)
#define ESC(p) sprintf("%c"+(p), 27)
*/
 
#define T_VT100_STATUS   "vt100-status" :\
               ([ "RESET" : ANSI("0;37;40"),\
                  "BOLD" : ANSI(7),\
                  "FLASH" : ANSI(5),\
                  "BLACK" : "",\
                  "RED" : ANSI(1),\
                  "GREEN" : ANSI(4),\
                  "ORANGE" : ANSI(1),\
                  "YELLOW" : ANSI(1),\
                  "BLUE" : ANSI(4),\
                  "CYAN" : ANSI(4),\
                  "MAGENTA" : ANSI(4),\
                  "BLACK" : "",\
                  "WHITE" : ANSI(1),\
                  "B_RED" : "",\
                  "B_GREEN" : "",\
                  "B_ORANGE" : "",\
                  "B_YELLOW" : "",\
                  "B_BLUE" : "",\
                  "B_CYAN" : "",\
                  "B_BLACK" : "",\
                  "B_WHITE" : "",\
                  "B_MAGENTA" : "",\
                  "STATUS" : ESC( "7" )+ESC( "[24;24r" )+\
                             ESC( "[25;1H" )+ESC( "[K" ),\
                  "WINDOW" : ESC( "[1;23r" )+ESC( "8" ),\
                  "INITTERM" : ESC( "[26;82H" )+"\n\n"+ESC( "[1;23r" )+\
                               ESC( "[23;1H" )+ESC( "7" ),\
                  "ENDTERM" : ESC( "[0r" )+ESC( "[25;81H" )+"\n", ])
 
