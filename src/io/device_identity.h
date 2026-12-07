#pragma once

#include <Arduino.h>

namespace DeviceIdentity {

String getWifiStaMac();
String getWifiApMac();
String getBleMac();
void getBleStaticAddrLe(uint8_t outAddrLe[6]);
String getMacSuffix();
String getBleDeviceName();
String getSoftApSsid();

}  // namespace DeviceIdentity
