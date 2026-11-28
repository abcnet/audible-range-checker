#pragma once

#define IDI_APP         1

/* effect sounds extracted from the original 1.010 exe */
#define IDW_CORRECT     201
#define IDW_WRONG       202

#define IDD_MAIN        102
#define IDD_VOLUME      129
#define IDD_ANSWER      138
#define IDD_WAVE        143
#define IDD_SHARE       150

/* main dialog */
#define IDC_G_CUR       1001
#define IDC_FREQ        1002
#define IDC_G_MANUAL    1003
#define IDC_8K          1004
#define IDC_16K         1005
#define IDC_UP1K        1006
#define IDC_DN1K        1007
#define IDC_UP100       1008
#define IDC_DN100       1009
#define IDC_UP10        1010
#define IDC_DN10        1011
#define IDC_G_CHECK     1012
#define IDC_START       1013
#define IDC_G_COUNT     1014
#define IDC_A1          1015
#define IDC_A2          1016
#define IDC_A3          1017
#define IDC_A4          1018
#define IDC_A5          1019
#define IDC_DK          1020
#define IDC_G_MAX       1021
#define IDC_MAXVAL      1022
#define IDC_G_RATE      1023
#define IDC_RATEVAL     1024
#define IDC_RATECNT     1025
#define IDC_CURAGE      1031
#define IDC_MAXAGE      1032
#define IDC_SHARE       1033
#define IDC_STATUS      1026
#define IDC_REPLAY      1030
#define IDC_RESET       1027
#define IDC_EXIT        1028

/* volume dialog */
#define IDC_V_GRP       1101
#define IDC_V_INFO      1102
#define IDC_V_CUR       1103
#define IDC_V_EDIT      1104
#define IDC_V_SLIDER    1105
#define IDC_V_WARN      1106
#define IDC_V_PLAY      1107
#define IDC_V_PHONES    1108

/* answer dialog */
#define IDC_A_MSG       1201
#define IDC_A_GRP       1202
#define IDC_A_PATTERN   1203
#define IDC_A_LEGEND    1204
#define IDC_A_REPLAY    1205

/* wave dialog */
#define IDC_W_FREQL     1301
#define IDC_W_FREQ      1302
#define IDC_W_FADE      1303
#define IDC_W_PREVIEW   1304
#define IDC_W_CREATE    1305
#define IDC_W_CLOSE     1306

/* share dialog */
#define IDC_SH_GLOBE    1401
#define IDC_SH_LANG     1402
#define IDC_SH_IMG      1403
#define IDC_SH_NICK     1404
#define IDC_SH_MSG      1405
#define IDC_SH_SAVE     1406
#define IDC_SH_COPY     1407

/* menu */
#define IDM_MKWAV       40001
#define IDM_EXIT        40002
#define IDM_VOLUME      40010
#define IDM_AUTO        40011
#define IDM_CONT        40012
#define IDM_NOISE       40013
#define IDM_LANG_AUTO   40020
#define IDM_LANG_FIRST  40100   /* 40100 + index into g_langs */
#define IDM_USAGE       40030
#define IDM_ABOUT       40031

#ifndef IDC_STATIC
#define IDC_STATIC      (-1)
#endif
