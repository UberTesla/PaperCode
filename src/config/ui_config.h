#pragma once

#include <Arduino.h>

// Display Dimensions
#define DISPLAY_WIDTH           960
#define DISPLAY_HEIGHT          540

// Frontlight Default, 5% Steps & 3 Configurable Presets
#define DEFAULT_FRONTLIGHT      0
#define FRONTLIGHT_STEP_PCT     5
#define LIGHT_PRESET_COUNT      3
#define DEFAULT_LIGHT_PRESET_1  25
#define DEFAULT_LIGHT_PRESET_2  55
#define DEFAULT_LIGHT_PRESET_3  90
#define FRONTLIGHT_BAR_LOW_MAX  35
#define FRONTLIGHT_BAR_MED_MAX  70
#define AUTODIM_DIM_PCT         FRONTLIGHT_STEP_PCT

// Status Bar Layout (960 x 52) — Top-Center Big Light + Auto-Sleep + Sleep Now
#define UI_STATUS_BAR_H         52
#define UI_STATUS_TEXT_Y        18
#define UI_PILL_Y               6
#define UI_PILL_H               40
#define UI_BADGE_X              10
#define UI_CONN_MIN_X           122
#define UI_CONN_MAX_X           372
#define UI_LIGHT_X              384
#define UI_LIGHT_W              192
#define UI_SLEEP_X              586
#define UI_SLEEP_W              62
#define UI_SLEEP_NOW_X          656
#define UI_SLEEP_NOW_W          62
#define UI_BATT_ICON_X          736
#define UI_BATT_ICON_Y          18
#define UI_BATT_ICON_W          28
#define UI_BATT_ICON_H          16
#define UI_BATT_TEXT_X          774

// Barcode Screen Layout + Per-Barcode Counter
#define UI_TITLE_Y              100
#define UI_TITLE_MIN_X          40
#define UI_TITLE_MAX_X          (DISPLAY_WIDTH - 40)
#define UI_QR_SIZE              264
#define UI_QR_Y                 118
#define UI_1D_X                 60
#define UI_1D_Y                 130
#define UI_1D_W                 840
#define UI_1D_H                 220
#define UI_CODE_MAX_X           730
#define UI_CODE_TEXT_Y          422
#define UI_NOTES_TEXT_Y         460
#define UI_COUNTER_X            744
#define UI_COUNTER_Y            406
#define UI_COUNTER_W            196
#define UI_COUNTER_H            62
#define UI_COUNTER_DEC_W        54

// Navigation Footer Layout
#define UI_NAV_TOP_Y            480
#define UI_NAV_BTN_Y            487
#define UI_NAV_BTN_H            46
#define UI_NAV_TEXT_Y           502
#define UI_NAV_PREV_X           20
#define UI_NAV_PREV_W           250
#define UI_NAV_MENU_X           325
#define UI_NAV_MENU_W           310
#define UI_NAV_NEXT_X           690
#define UI_NAV_NEXT_W           250

#define UI_NAV4_PREV_X          20
#define UI_NAV4_PREV_W          210
#define UI_NAV4_LIB_X           245
#define UI_NAV4_LIB_W           225
#define UI_NAV4_SYNC_X          485
#define UI_NAV4_SYNC_W          225
#define UI_NAV4_NEXT_X          725
#define UI_NAV4_NEXT_W          215

// On-Device Browser Layout (960 x 540)
#define UI_BR_TAB_H             54
#define UI_BR_TAB_COUNT         5
static const int32_t UI_BR_TAB_BOUNDS[] = {0, 185, 375, 575, 775, 960};

#define UI_BR_ITEMS_PER_PAGE    5
#define UI_BR_LIST_Y            64
#define UI_BR_ROW_H             78
#define UI_BR_ROW_STEP          82
#define UI_BR_ROW_X             20
#define UI_BR_ROW_W             920

#define UI_BR_Q_UP_MIN_X        575
#define UI_BR_Q_UP_MAX_X        665
#define UI_BR_Q_DN_MIN_X        675
#define UI_BR_Q_DN_MAX_X        765
#define UI_BR_Q_REM_MIN_X       775
#define UI_BR_Q_REM_MAX_X       930

#define UI_BR_L_ADD_MIN_X       530
#define UI_BR_L_ADD_MAX_X       660
#define UI_BR_L_EDIT_MIN_X      670
#define UI_BR_L_EDIT_MAX_X      795
#define UI_BR_L_DEL_MIN_X       805
#define UI_BR_L_DEL_MAX_X       930

#define UI_BR_P_LOAD_MIN_X      505
#define UI_BR_P_LOAD_MAX_X      615
#define UI_BR_P_ADD_MIN_X       625
#define UI_BR_P_ADD_MAX_X       720
#define UI_BR_P_EDIT_MIN_X      730
#define UI_BR_P_EDIT_MAX_X      825
#define UI_BR_P_DEL_MIN_X       835
#define UI_BR_P_DEL_MAX_X       930

// Enlarged Settings Tab Layout
#define UI_SET_LIGHT_BOX_Y      64
#define UI_SET_LIGHT_BOX_H      208
#define UI_SET_SLOT_Y           74
#define UI_SET_SLOT_H           46
#define UI_SET_SLOT0_X          36
#define UI_SET_SLOT0_W          195
#define UI_SET_SLOT1_X          243
#define UI_SET_SLOT1_W          220
#define UI_SET_SLOT2_X          475
#define UI_SET_SLOT2_W          220
#define UI_SET_SLOT3_X          707
#define UI_SET_SLOT3_W          217
#define UI_SET_BAR_X            40
#define UI_SET_BAR_Y            132
#define UI_SET_BAR_W            880
#define UI_SET_BAR_H            50
#define UI_SET_BAR_STEPS        20
#define UI_SET_STEP_BTN_Y       194
#define UI_SET_STEP_BTN_H       66
#define UI_SET_BTN_DEC_X        40
#define UI_SET_BTN_DEC_W        250
#define UI_SET_BTN_INC_X        305
#define UI_SET_BTN_INC_W        250
#define UI_SET_BTN_MAX_X        570
#define UI_SET_BTN_MAX_W        170
#define UI_SET_BTN_RST_X        755
#define UI_SET_BTN_RST_W        165

#define UI_SET_SLEEP_BOX_Y      282
#define UI_SET_SLEEP_BOX_H      96
#define UI_SET_AUTO_BTN_X       36
#define UI_SET_AUTO_BTN_W       213
#define UI_SET_AUTODIM_BTN_X    261
#define UI_SET_AUTODIM_BTN_W    213
#define UI_SET_S3W_BTN_X        486
#define UI_SET_S3W_BTN_W        213
#define UI_SET_RSTCNT_BTN_X     711
#define UI_SET_RSTCNT_BTN_W     213
#define UI_SET_SLEEP_BTN_Y      296
#define UI_SET_SLEEP_BTN_H      68

#define UI_SET_INFO_BOX_Y       388
#define UI_SET_INFO_BOX_H       84
#define UI_SET_INFO_TEXT_MAX_W  470
#define UI_SET_XFER_BTN_Y       397
#define UI_SET_XFER_BTN_H       66
#define UI_SET_EXPORT_BTN_X     524
#define UI_SET_EXPORT_BTN_W     126
#define UI_SET_MERGE_BTN_X      660
#define UI_SET_MERGE_BTN_W      126
#define UI_SET_IMPORT_BTN_X     796
#define UI_SET_IMPORT_BTN_W     128

#define UI_SET_FOOT_BLE_X       20
#define UI_SET_FOOT_BLE_W       174
#define UI_SET_FOOT_AP_X        206
#define UI_SET_FOOT_AP_W        174
#define UI_SET_FOOT_LAN_X       392
#define UI_SET_FOOT_LAN_W       174
#define UI_SET_FOOT_WIFI_X      578
#define UI_SET_FOOT_WIFI_W      174
#define UI_SET_FOOT_REBOOT_X    764
#define UI_SET_FOOT_REBOOT_W    176

// On-Screen Touch Keyboard & Editor Layout
#define UI_KB_HEADER_H          54
#define UI_KB_INPUT_Y           64
#define UI_KB_INPUT_H           56
#define UI_KB_GRID_Y            132
#define UI_KB_ROW_H             74
#define UI_KB_ROW_GAP           8
#define UI_KB_FOOT_Y            466
#define UI_KB_FOOT_H            64

// Wi-Fi / BLE Portal Screen Layout
#define UI_WIFI_HEADER_H        50
#define UI_WIFI_SUB_Y           72
#define UI_WIFI_BOX_Y           108
#define UI_WIFI_BOX_W           390
#define UI_WIFI_BOX_H           342
#define UI_WIFI_LEFT_X          60
#define UI_WIFI_RIGHT_X         510
#define UI_WIFI_QR_SIZE         220
#define UI_WIFI_QR_Y            158
#define UI_WIFI_FOOTER_Y        475

// On-Device Wi-Fi Picker Layout (960 x 540)
#define UI_WP_HEADER_H          54
#define UI_WP_CLOSE_X           775
#define UI_WP_SUB_Y             60
#define UI_WP_SUB_H             44
#define UI_WP_TAB_SAVED_X       20
#define UI_WP_TAB_SAVED_W       280
#define UI_WP_TAB_SCAN_X        315
#define UI_WP_TAB_SCAN_W        300
#define UI_WP_TAB_NEW_X         630
#define UI_WP_TAB_NEW_W         310
#define UI_WP_LIST_Y            116
#define UI_WP_ROW_H             80
#define UI_WP_ROW_STEP          86
#define UI_WP_ITEMS_PER_PAGE    4
#define UI_WP_PASS_BTN_X        640
#define UI_WP_PASS_BTN_W        154
#define UI_WP_DEL_BTN_X         804
#define UI_WP_DEL_BTN_W         120
#define UI_WP_SSID_MAX_LEN      32
#define UI_WP_PASS_MAX_LEN      64

// Touch Interaction Zones & Debounce
#define TOUCH_INIT_DELAY_MS     300
#define TOUCH_DEBOUNCE_MS       350
#define TOUCH_POLL_MS           30
#define TOUCH_RELEASE_SAMPLES   2
#define TOUCH_ZONE_TOP_MAX_Y    72
#define TOUCH_TOP_LIGHT_MIN_X   378
#define TOUCH_TOP_LIGHT_MAX_X   580
#define TOUCH_TOP_SLEEP_MIN_X   581
#define TOUCH_TOP_SLEEP_MAX_X   652
#define TOUCH_TOP_NOW_MIN_X     653
#define TOUCH_TOP_NOW_MAX_X     728
#define TOUCH_ZONE_NAV_MIN_Y    468
#define TOUCH_PORTAL_NAV_MIN_Y  456
#define TOUCH_ZONE_PREV_MAX_X   305
#define TOUCH_ZONE_MENU_MAX_X   655
#define TOUCH_NAV4_PREV_MAX_X   238
#define TOUCH_NAV4_LIB_MAX_X    478
#define TOUCH_NAV4_SYNC_MAX_X   718
