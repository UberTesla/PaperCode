#pragma once

#include <Arduino.h>

namespace DeviceIdentity {

String getWifiStaMac();
String getWifiApMac();
String getBleMac();
String getMacSuffix();
String getBleDeviceName();
String getSoftApSsid();

}  // namespace DeviceIdentity
