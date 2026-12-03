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

// Status Bar Layout (960 x 48)
#define UI_STATUS_BAR_H         48
#define UI_STATUS_TEXT_Y        16
#define UI_PILL_Y               8
#define UI_PILL_H               32
#define UI_BADGE_X              14
#define UI_CONN_MIN_X           160
#define UI_CONN_MAX_X           544
#define UI_LIGHT_X              556
#define UI_LIGHT_W              68
#define UI_SLEEP_X              634
#define UI_SLEEP_W              76
#define UI_BATT_ICON_X          734
#define UI_BATT_ICON_Y          16
#define UI_BATT_ICON_W          28
#define UI_BATT_ICON_H          16
#define UI_BATT_TEXT_X          772

// Barcode Screen Layout
#define UI_TITLE_Y              98
#define UI_TITLE_MIN_X          40
#define UI_TITLE_MAX_X          (DISPLAY_WIDTH - 40)
#define UI_QR_SIZE              270
#define UI_QR_Y                 118
#define UI_1D_X                 60
#define UI_1D_Y                 130
#define UI_1D_W                 840
#define UI_1D_H                 220
#define UI_CODE_TEXT_Y          402
#define UI_NOTES_TEXT_Y         438

// Navigation Footer Layout (Shared + 4-Button Barcode Bar + 3-Button Sync Bar)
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

#define UI_BR_L_ADD_MIN_X       575
#define UI_BR_L_ADD_MAX_X       765
#define UI_BR_L_DEL_MIN_X       775
#define UI_BR_L_DEL_MAX_X       930

#define UI_BR_P_LOAD_MIN_X      545
#define UI_BR_P_LOAD_MAX_X      680
#define UI_BR_P_ADD_MIN_X       690
#define UI_BR_P_ADD_MAX_X       815
#define UI_BR_P_DEL_MIN_X       825
#define UI_BR_P_DEL_MAX_X       930

// Browser Settings Tab Layout
#define UI_SET_LIGHT_BOX_Y      68
#define UI_SET_LIGHT_BOX_H      184
#define UI_SET_SLOT_Y           76
#define UI_SET_SLOT_H           40
#define UI_SET_SLOT0_X          40
#define UI_SET_SLOT0_W          185
#define UI_SET_SLOT1_X          240
#define UI_SET_SLOT1_W          215
#define UI_SET_SLOT2_X          470
#define UI_SET_SLOT2_W          215
#define UI_SET_SLOT3_X          700
#define UI_SET_SLOT3_W          220
#define UI_SET_BAR_X            60
#define UI_SET_BAR_Y            128
#define UI_SET_BAR_W            840
#define UI_SET_BAR_H            38
#define UI_SET_BAR_STEPS        20
#define UI_SET_STEP_BTN_Y       180
#define UI_SET_STEP_BTN_H       56
#define UI_SET_BTN_DEC_X        60
#define UI_SET_BTN_DEC_W        205
#define UI_SET_BTN_INC_X        285
#define UI_SET_BTN_INC_W        205
#define UI_SET_BTN_MAX_X        510
#define UI_SET_BTN_MAX_W        185
#define UI_SET_BTN_RST_X        715
#define UI_SET_BTN_RST_W        185

#define UI_SET_SLEEP_BOX_Y      266
#define UI_SET_SLEEP_BOX_H      90
#define UI_SET_SLEEP_BTN_X      640
#define UI_SET_SLEEP_BTN_Y      284
#define UI_SET_SLEEP_BTN_W      260
#define UI_SET_SLEEP_BTN_H      52

#define UI_SET_INFO_BOX_Y       370
#define UI_SET_INFO_BOX_H       96

#define UI_SET_FOOT_WIFI_X      20
#define UI_SET_FOOT_WIFI_W      290
#define UI_SET_FOOT_BLE_X       330
#define UI_SET_FOOT_BLE_W       290
#define UI_SET_FOOT_REBOOT_X    640
#define UI_SET_FOOT_REBOOT_W    300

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

// Touch Interaction Zones & Debounce
#define TOUCH_INIT_DELAY_MS     300
#define TOUCH_DEBOUNCE_MS       350
#define TOUCH_POLL_MS           30
#define TOUCH_RELEASE_SAMPLES   2
#define TOUCH_ZONE_TOP_MAX_Y    60
#define TOUCH_TOP_LIGHT_MIN_X   550
#define TOUCH_TOP_LIGHT_MAX_X   629
#define TOUCH_TOP_SLEEP_MIN_X   630
#define TOUCH_TOP_SLEEP_MAX_X   718
#define TOUCH_ZONE_NAV_MIN_Y    460
#define TOUCH_ZONE_PREV_MAX_X   305
#define TOUCH_ZONE_MENU_MAX_X   655
#define TOUCH_NAV4_PREV_MAX_X   238
#define TOUCH_NAV4_LIB_MAX_X    478
#define TOUCH_NAV4_SYNC_MAX_X   718
