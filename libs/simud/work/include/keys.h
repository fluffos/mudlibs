#ifndef _KEYS_H_
#define _KEYS_H_

#define MAX_KEY_INDEX  299

#define KEY_NONE       -2
#define KEY_UNKNOWN    -1
#define KEY_F1         11
#define KEY_F2         12
#define KEY_F3         13
#define KEY_F4         14
#define KEY_F5         15
#define KEY_F6         16
#define KEY_F7         17
#define KEY_F8         18
#define KEY_F9         19
#define KEY_F10        20
#define KEY_F11        21
#define KEY_F12        22
#define KEY_CTRL_A     100
#define KEY_HOME       100
#define KEY_CTRL_B     101
#define KEY_CTRL_C     102
#define KEY_CTRL_D     103
#define KEY_CTRL_E     104
#define KEY_END        104
#define KEY_CTRL_F     105
#define KEY_CTRL_G     106
#define KEY_CTRL_H     107
#define KEY_BACKSPACE  107
#define KEY_CTRL_I     108
#define KEY_TAB        108
#define KEY_CTRL_J     109
#define KEY_LF         109
#define KEY_CTRL_K     110
#define KEY_CTRL_L     111
#define KEY_CTRL_M     112
#define KEY_CR         112
#define KEY_CTRL_N     113
#define KEY_CTRL_O     114
#define KEY_CTRL_P     115
#define KEY_CTRL_Q     116
#define KEY_CTRL_R     117
#define KEY_CTRL_S     118
#define KEY_CTRL_T     119
#define KEY_CTRL_U     120
#define KEY_PGUP       120
#define KEY_CTRL_V     121
#define KEY_PGDN       121
#define KEY_CTRL_W     122
#define KEY_CTRL_X     123
#define KEY_CTRL_Y     124
#define KEY_CTRL_Z     125
#define KEY_UP         200
#define KEY_DOWN       201
#define KEY_LEFT       202
#define KEY_RIGHT      203
#define KEY_DELETE     207
#define KEY_INSERT     210

#define KEY_NAMES ([ \
  KEY_F1: "function1", \
  KEY_F2: "function2", \
  KEY_F3: "function3", \
  KEY_F4: "function4", \
  KEY_F5: "function5", \
  KEY_F6: "function6", \
  KEY_F7: "function7", \
  KEY_F8: "function8", \
  KEY_F9: "function9", \
  KEY_F10: "function10", \
  KEY_F11: "function11", \
  KEY_F12: "function12", \
  KEY_CTRL_B: "control-b", \
  KEY_CTRL_C: "control-c", \
  KEY_CTRL_D: "control-d", \
  KEY_CTRL_F: "control-f", \
  KEY_CTRL_G: "control-g", \
  KEY_BACKSPACE: "backspace", \
  KEY_TAB: "tab", \
  KEY_LF: "linefeed", \
  KEY_CTRL_K: "control-k", \
  KEY_CTRL_L: "control-l", \
  KEY_CR: "carriage-return", \
  KEY_CTRL_N: "control-n", \
  KEY_CTRL_O: "control-o", \
  KEY_CTRL_P: "control-p", \
  KEY_CTRL_Q: "control-q", \
  KEY_CTRL_R: "control-r", \
  KEY_CTRL_S: "control-s", \
  KEY_CTRL_T: "control-t", \
  KEY_CTRL_W: "control-w", \
  KEY_CTRL_X: "control-x", \
  KEY_CTRL_Y: "control-y", \
  KEY_CTRL_Z: "control-z", \
  KEY_UP: "move-up", \
  KEY_DOWN: "move-down", \
  KEY_LEFT: "move-left", \
  KEY_RIGHT: "move-right", \
  KEY_PGDN: "move-page-down", \
  KEY_PGUP: "move-page-up", \
  KEY_DELETE: "delete-right", \
  KEY_END: "end-of-line", \
  KEY_HOME: "start-of-line", \
  KEY_INSERT: "insert-mode" \
])

#define DEFAULT_KEYS ([ \
   "\x1b\x4f\x41":KEY_UP, \
   "\x1b\x4f\x42":KEY_DOWN, \
   "\x1b\x4f\x44":KEY_LEFT, \
   "\x1b\x4f\x43":KEY_RIGHT, \
   "\x1b\x5b\x41":KEY_UP, \
   "\x1b\x5b\x42":KEY_DOWN, \
   "\x1b\x5b\x44":KEY_LEFT, \
   "\x1b\x5b\x43":KEY_RIGHT, \
   "\x1b\x41":KEY_UP, \
   "\x1b\x42":KEY_DOWN, \
   "\x1b\x44":KEY_LEFT, \
   "\x1b\x43":KEY_RIGHT, \
   "\x1b\x5b\x36\x7e":KEY_PGDN, \
   "\x1b\x5b\x35\x7e":KEY_PGUP, \
   "\x7f":KEY_BACKSPACE, \
   "\x1b\x5b\x33\x7e":KEY_DELETE, \
   "\x1b\x5b\x34\x7e":KEY_END, \
   "\x1b\x5b\x31\x7e":KEY_HOME,\
   "\x1b\x5b\x32\x7e":KEY_HOME,\
   "\x1b\x5b\x38\x7e":KEY_END, \
   "\x1b\x4f\x48":KEY_HOME, \
   "\x1b\x4f\x46":KEY_END, \
   "\x1b\x5b\x37\x7e":KEY_HOME, \
   "\x1b\x5b\x48":KEY_HOME, \
   "\x1b\x5b\x46":KEY_END, \
   "\x1b\x5b\x4c":KEY_INSERT, \
   "\x1b\x40":KEY_INSERT, \
   "\x1b\x5b\x31\x31\x7e":KEY_F1, \
   "\x1b\x5b\x31\x32\x7e":KEY_F2, \
   "\x1b\x5b\x31\x33\x7e":KEY_F3, \
   "\x1b\x5b\x31\x34\x7e":KEY_F4, \
   "\x1b\x5b\x31\x35\x7e":KEY_F5, \
   "\x1b\x5b\x31\x36\x7e":KEY_F6, \
   "\x1b\x5b\x31\x37\x7e":KEY_F7, \
   "\x1b\x5b\x31\x38\x7e":KEY_F8, \
   "\x1b\x5b\x31\x39\x7e":KEY_F9, \
   "\x1b\x5b\x31\x3a\x7e":KEY_F10, \
   "\x1b\x5b\x31\x3b\x7e":KEY_F11, \
   "\x1b\x5b\x31\x3c\x7e":KEY_F12, \
   "\x1b\x5b\x5b\x41":KEY_F1, \
   "\x1b\x5b\x5b\x42":KEY_F2, \
   "\x1b\x5b\x5b\x43":KEY_F3, \
   "\x1b\x5b\x5b\x44":KEY_F4, \
   "\x1b\x5b\x5b\x45":KEY_F5, \
   "\x01":KEY_HOME, \
   "\x02":KEY_CTRL_B, \
   "\x03":KEY_CTRL_C, \
   "\x04":KEY_CTRL_D, \
   "\x05":KEY_END, \
   "\x06":KEY_CTRL_F, \
   "\x07":KEY_CTRL_G, \
   "\x08":KEY_CTRL_H, \
   "\x09":KEY_CTRL_I, \
   "\x0a":KEY_LF, \
   "\x0b":KEY_CTRL_K, \
   "\x0c":KEY_CTRL_L, \
   "\x0d":KEY_CTRL_M, \
   "\x0e":KEY_CTRL_N, \
   "\x0f":KEY_CTRL_O, \
   "\x10":KEY_CTRL_P, \
   "\x11":KEY_CTRL_Q, \
   "\x12":KEY_CTRL_R, \
   "\x13":KEY_CTRL_S, \
   "\x14":KEY_CTRL_T, \
   "\x15":KEY_PGUP, \
   "\x16":KEY_PGDN, \
   "\x17":KEY_CTRL_W, \
   "\x18":KEY_CTRL_X, \
   "\x19":KEY_CTRL_Y, \
   "\x1a":KEY_CTRL_Z, \
   "\x1b\x4f\x50":KEY_F1, \
   "\x1b\x4f\x51":KEY_F2, \
   "\x1b\x4f\x52":KEY_F3, \
   "\x1b\x4f\x53":KEY_F4, \
   "\x1b\x4f\x74":KEY_F5, \
   "\x1b\x4f\x75":KEY_F6, \
   "\x1b\x4f\x76":KEY_F7, \
   "\x1b\x4f\x6c":KEY_F8, \
   "\x1b\x4f\x77":KEY_F9, \
   "\x1b\x4f\x78":KEY_F10, \
   "\x1b\x4f\x79":KEY_F11, \
   "\x1b\x4f\x7a":KEY_F12, \
   "\x1b\x5b\x4d":KEY_F1, \
   "\x1b\x5b\x4e":KEY_F2, \
   "\x1b\x5b\x4f":KEY_F3, \
   "\x1b\x5b\x50":KEY_F4, \
   "\x1b\x5b\x51":KEY_F5, \
   "\x1b\x5b\x52":KEY_F6, \
   "\x1b\x5b\x53":KEY_F7, \
   "\x1b\x5b\x54":KEY_F8, \
   "\x1b\x5b\x55":KEY_F9, \
   "\x1b\x5b\x56":KEY_F10, \
   "\x1b\x5b\x57":KEY_F11, \
   "\x1b\x5b\x58":KEY_F12 \
])

#endif