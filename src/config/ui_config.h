#pragma once

#include <Arduino.h>

// Display Dimensions
#define DISPLAY_WIDTH         960
#define DISPLAY_HEIGHT        540

// Frontlight Default & Presets (0 = off to save battery)
#define DEFAULT_FRONTLIGHT    0
static const uint8_t FRONTLIGHT_STEPS[] = {0, 64, 140, 230};
static const size_t FRONTLIGHT_STEP_COUNT = sizeof(FRONTLIGHT_STEPS) / sizeof(FRONTLIGHT_STEPS[0]);

// Status Bar Layout (960 x 48)
#define UI_STATUS_BAR_H       48
#define UI_STATUS_TEXT_Y      16
#define UI_PILL_Y             8
#define UI_PILL_H             32
#define UI_BADGE_X            14
#define UI_CONN_MIN_X         160
#define UI_CONN_MAX_X         430
#define UI_LIGHT_X            440
#define UI_LIGHT_W            124
#define UI_SLEEP_X            576
#define UI_SLEEP_W            140
#define UI_BATT_ICON_X        734
#define UI_BATT_ICON_Y        16
#define UI_BATT_ICON_W        28
#define UI_BATT_ICON_H        16
#define UI_BATT_TEXT_X        772

// Barcode Screen Layout
#define UI_TITLE_Y            98
#define UI_TITLE_MIN_X        40
#define UI_TITLE_MAX_X        (DISPLAY_WIDTH - 40)
#define UI_QR_SIZE            270
#define UI_QR_Y               118
#define UI_1D_X               60
#define UI_1D_Y               130
#define UI_1D_W               840
#define UI_1D_H               220
#define UI_CODE_TEXT_Y        402
#define UI_NOTES_TEXT_Y       438

// Navigation Footer Layout
#define UI_NAV_TOP_Y          480
#define UI_NAV_BTN_Y          487
#define UI_NAV_BTN_H          46
#define UI_NAV_TEXT_Y         502
#define UI_NAV_PREV_X         20
#define UI_NAV_PREV_W         250
#define UI_NAV_MENU_X         325
#define UI_NAV_MENU_W         310
#define UI_NAV_NEXT_X         690
#define UI_NAV_NEXT_W         250

// Wi-Fi / BLE Portal Screen Layout
#define UI_WIFI_HEADER_H      50
#define UI_WIFI_SUB_Y         72
#define UI_WIFI_BOX_Y         108
#define UI_WIFI_BOX_W         390
#define UI_WIFI_BOX_H         342
#define UI_WIFI_LEFT_X        60
#define UI_WIFI_RIGHT_X       510
#define UI_WIFI_QR_SIZE       220
#define UI_WIFI_QR_Y          158
#define UI_WIFI_FOOTER_Y      475

// Touch Interaction Zones & Debounce
#define TOUCH_INIT_DELAY_MS   300
#define TOUCH_DEBOUNCE_MS     350
#define TOUCH_POLL_MS         30
#define TOUCH_RELEASE_SAMPLES 2
#define TOUCH_ZONE_TOP_MAX_Y  60
#define TOUCH_TOP_LIGHT_MIN_X 434
#define TOUCH_TOP_LIGHT_MAX_X 570
#define TOUCH_TOP_SLEEP_MIN_X 571
#define TOUCH_TOP_SLEEP_MAX_X 724
#define TOUCH_ZONE_NAV_MIN_Y  460
#define TOUCH_ZONE_PREV_MAX_X 305
#define TOUCH_ZONE_MENU_MAX_X 655
