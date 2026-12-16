/*
#define ANSI(p) sprintf("%c["+(p)+"m", 27)
#define ESC(p) sprintf("%c"+(p), 27)
*/
 
 
 
#define T_FREEDOM "freedom" :\
                      ([ "RESET" : ESC("G0"),\
                         "BOLD" : ESC("G@"),\
                         "FLASH" : ESC("G2"),\
                         "BLACK" : "",\
                         "RED" : "",\
                         "GREEN" : "",\
                         "ORANGE" : "",\
                         "YELLOW" : "",\
                         "BLUE" : "",\
                         "CYAN" : "",\
                         "MAGENTA" : "",\
                         "BLACK" : "",\
                         "WHITE" : "",\
                         "B_RED" : ESC("GD"),\
                         "B_GREEN" : ESC("GD"),\
                         "B_ORANGE" : ESC("G4"),\
                         "B_YELLOW" : ESC("G4"),\
                         "B_BLUE" : ESC("G4"),\
                         "B_CYAN" : ESC("GD"),\
                         "B_BLACK" : ESC("GD"),\
                         "B_WHITE" : ESC("G4"), /* 47? */\
                         "B_MAGENTA" : ESC("G4"),\
                         "STATUS": "",\
                         "WINDOW": "\n",\
                         "INITTERM": "",\
                         "ENDTERM": "", ])
 
