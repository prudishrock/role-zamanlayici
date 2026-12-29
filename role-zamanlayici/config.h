#pragma once
// Kendi ağın için secrets.example.h dosyasını secrets.h adıyla kopyala.
#if __has_include("secrets.h")
#include "secrets.h"
#else
#define WIFI_SSID "Wokwi-GUEST"  // Wokwi simülatörünün açık ağı
#define WIFI_PASS ""
#define WEB_USER "admin"
#define WEB_PASS ""  // boşsa değişiklik istekleri reddedilir
#endif

#define TIMEZONE "<+03>-3"  // Türkiye
#define NTP_SERVER "pool.ntp.org"

#define RELAY_COUNT 4
#define MAX_RULES 32
#define RELAY_ACTIVE_LOW 1
static const uint8_t RELAY_PINS[RELAY_COUNT] = {16, 17, 18, 19};
