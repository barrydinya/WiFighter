#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <NimBLEDevice.h>
#include <Preferences.h>
#include "oui.h"
#include <esp_wifi.h>
#include <esp_sleep.h>

#define FW_VERSION "3.8.0"
#define MAX_DEV 28
#define PROBE_SLOTS 12
#define ALLOW_SLOTS 6
#define WIFI_PASSIVE_MS_PER_CH 250
#define BLE_SCAN_MS 2500

enum Screen { SCR_HOME, SCR_MENU, SCR_DEVICES, SCR_ALERTS, SCR_ALLOW, SCR_SETTINGS, SCR_DETAIL, SCR_CONFIRM, SCR_ABOUT };
enum Phase { PH_WAIT, PH_WIFI_START, PH_WIFI_POLL, PH_PROBE_ARM, PH_PROBE_CH, PH_PROBE_DONE, PH_BLE, PH_FINISH };
enum Kind { KIND_WIFI = 0, KIND_PROBE = 1, KIND_BLE = 2 };
enum Tag { TAG_NONE = 0, TAG_HIGH = 1 };

struct Dev {
  bool used;
  bool left;
  uint8_t mac[6];
  char ssid[18];
  char name[18];
  int8_t rssi;
  uint16_t hits;
  uint32_t lastMs;
  Kind kind;
  Tag tag;
};

struct ProbeHit {
  bool used;
  uint8_t mac[6];
  char ssid[18];
  int8_t rssi;
};

Dev g_devs[MAX_DEV];
ProbeHit g_probes[PROBE_SLOTS];
portMUX_TYPE g_probeMux = portMUX_INITIALIZER_UNLOCKED;
Screen g_screen = SCR_HOME;
Phase g_phase = PH_WAIT;
bool g_scanning = true;
bool g_wifiOn = true, g_bleOn = true, g_probesOn = true;
uint16_t g_scanPeriodSec = 15, g_leftWinSec = 45;
bool g_sleepOnIdle = false;
uint32_t g_bootMs = 0, g_lastScan = 0, g_lastInputMs = 0, g_phaseT = 0;
uint8_t g_bright = 80;
bool g_dimmed = false;
uint32_t g_btnBDown = 0;
bool g_holdConsumed = false;
bool g_uiForce = false;
Screen g_painted = SCR_HOME;
int g_menuIdx = 0, g_listIdx = 0, g_setIdx = 0, g_detailIdx = -1;
int g_lastLeft = -1;
uint8_t g_allow[ALLOW_SLOTS][6];
int g_allowCount = 0;
char g_status[24] = "boot";
char g_toast[32] = "";
uint32_t g_toastUntil = 0;
char g_bootErr[32] = "";
char g_radioErr[32] = "";
bool g_bleReady = false, g_bleStarted = false;
uint8_t g_probeCh = 0, g_hopCh = 1;
uint8_t g_probeCount = 0;
bool g_cycleErr = false;

Preferences g_prefs;

static void setBootErr(const char* m) { strncpy(g_bootErr, m, sizeof(g_bootErr)-1); }
static void setRadioErr(const char* m) { strncpy(g_radioErr, m, sizeof(g_radioErr)-1); g_cycleErr = true; }

static const char* boardLabel() {
#ifdef WIFIGHTER_BOARD_PLUS2
  return "StickC Plus2";
#else
  return "StickC Plus";
#endif
}

static int boardMah() {
#ifdef WIFIGHTER_BOARD_PLUS2
  return 200;
#else
  return 120;
#endif
}

static const char* phaseLabel() {
  switch (g_phase) {
    case PH_WAIT: return "wait";
    case PH_WIFI_START: case PH_WIFI_POLL: return "WiFi";
    case PH_PROBE_ARM: case PH_PROBE_CH: case PH_PROBE_DONE: return "probe";
    case PH_BLE: return "BLE";
    case PH_FINISH: return "done";
    default: return "?";
  }
}

static uint16_t phaseColor() {
  switch (g_phase) {
    case PH_WIFI_START: case PH_WIFI_POLL: return 0x07E0; // green
    case PH_PROBE_ARM: case PH_PROBE_CH: case PH_PROBE_DONE: return 0xFD20; // amber
    case PH_BLE: return 0x07FF; // cyan
    default: return 0xC618;
  }
}

static void macFmt(const uint8_t* m, char* out, size_t n) {
  snprintf(out, n, "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
}

static bool macEq(const uint8_t* a, const uint8_t* b) { return memcmp(a, b, 6) == 0; }

static bool isAllowed(const uint8_t* mac) {
  for (int i = 0; i < g_allowCount; i++) if (macEq(g_allow[i], mac)) return true;
  return false;
}

static void loadPrefs() {
  g_prefs.begin("wifighter", true);
  g_wifiOn = g_prefs.getBool("wifi", true);
  g_bleOn = g_prefs.getBool("ble", true);
  g_probesOn = g_prefs.getBool("probes", true);
  g_scanPeriodSec = g_prefs.getUShort("period", 15);
  g_leftWinSec = g_prefs.getUShort("leftwin", 45);
  g_sleepOnIdle = g_prefs.getBool("sleep", false);
  g_bright = g_prefs.getUChar("bright", 80);
  g_allowCount = g_prefs.getUChar("allowN", 0);
  if (g_allowCount > ALLOW_SLOTS) g_allowCount = ALLOW_SLOTS;
  for (int i = 0; i < g_allowCount; i++) {
    char key[8]; snprintf(key, sizeof(key), "a%d", i);
    g_prefs.getBytes(key, g_allow[i], 6);
  }
  g_prefs.end();
}

static void savePrefs() {
  g_prefs.begin("wifighter", false);
  g_prefs.putBool("wifi", g_wifiOn);
  g_prefs.putBool("ble", g_bleOn);
  g_prefs.putBool("probes", g_probesOn);
  g_prefs.putUShort("period", g_scanPeriodSec);
  g_prefs.putUShort("leftwin", g_leftWinSec);
  g_prefs.putBool("sleep", g_sleepOnIdle);
  g_prefs.putUChar("bright", g_bright);
  g_prefs.putUChar("allowN", g_allowCount);
  for (int i = 0; i < g_allowCount; i++) {
    char key[8]; snprintf(key, sizeof(key), "a%d", i);
    g_prefs.putBytes(key, g_allow[i], 6);
  }
  g_prefs.end();
}

static void addAllow(const uint8_t* mac) {
  if (isAllowed(mac) || g_allowCount >= ALLOW_SLOTS) return;
  memcpy(g_allow[g_allowCount], mac, 6);
  g_allowCount++;
  savePrefs();
}

static void removeAllow(int idx) {
  if (idx < 0 || idx >= g_allowCount) return;
  for (int i = idx; i < g_allowCount - 1; i++) memcpy(g_allow[i], g_allow[i+1], 6);
  g_allowCount--;
  savePrefs();
}

static int findDev(const uint8_t* mac) {
  for (int i = 0; i < MAX_DEV; i++) if (g_devs[i].used && macEq(g_devs[i].mac, mac)) return i;
  return -1;
}

static int allocDev() {
  for (int i = 0; i < MAX_DEV; i++) if (!g_devs[i].used) return i;
  // replace oldest
  int oldest = 0;
  for (int i = 1; i < MAX_DEV; i++) if (g_devs[i].lastMs < g_devs[oldest].lastMs) oldest = i;
  return oldest;
}

static void upsert(const uint8_t* mac, const char* name, int8_t rssi, Kind kind, const char* ssid, uint8_t tag) {
  if (isAllowed(mac)) return;
  int idx = findDev(mac);
  if (idx < 0) idx = allocDev();
  Dev& d = g_devs[idx];
  memcpy(d.mac, mac, 6);
  d.used = true;
  d.left = false;
  d.rssi = rssi;
  d.hits++;
  d.lastMs = millis();
  d.kind = kind;
  if (tag == TAG_HIGH) d.tag = TAG_HIGH;
  if (name && name[0]) strncpy(d.name, name, 17);
  if (ssid && ssid[0]) strncpy(d.ssid, ssid, 17);
}

static void markLeft() {
  uint32_t now = millis();
  uint32_t win = (uint32_t)g_leftWinSec * 1000UL;
  int newestLeft = -1;
  uint32_t newestMs = 0;
  for (int i = 0; i < MAX_DEV; i++) {
    if (!g_devs[i].used) continue;
    if (now - g_devs[i].lastMs > win) {
      if (!g_devs[i].left) {
        g_devs[i].left = true;
        if (g_devs[i].lastMs > newestMs) {
          newestMs = g_devs[i].lastMs;
          newestLeft = i;
        }
      }
    } else {
      g_devs[i].left = false;
    }
  }
  if (newestLeft >= 0) {
    g_lastLeft = newestLeft;
    saveLastLeft();
  }
}

static void clearTable() {
  memset(g_devs, 0, sizeof(g_devs));
  g_lastLeft = -1;
}

static void dumpSerial() {
  Serial.println("[WF] Device table:");
  for (int i = 0; i < MAX_DEV; i++) {
    if (!g_devs[i].used) continue;
    char mac[18]; macFmt(g_devs[i].mac, mac, sizeof(mac));
    Serial.printf("  %s %s rssi=%d hits=%u left=%d tag=%d name=%s ssid=%s\n",
                  mac, g_devs[i].kind==KIND_WIFI?"W":g_devs[i].kind==KIND_PROBE?"P":"B",
                  g_devs[i].rssi, g_devs[i].hits, g_devs[i].left, g_devs[i].tag,
                  g_devs[i].name, g_devs[i].ssid);
  }
}

static void noteInput() {
  g_lastInputMs = millis();
  if (g_dimmed) {
    g_dimmed = false;
    M5.Display.setBrightness(g_bright);
  }
}

static void tickPower() {
  if (!g_sleepOnIdle) return;
  if (millis() - g_lastInputMs > 30000 && !g_dimmed) {
    g_dimmed = true;
    M5.Display.setBrightness(10);
  }
  // Optional deep sleep on long idle could be added, but keep simple
}

static void restoreLastLeft() {
  g_prefs.begin("wifighter", true);
  uint8_t mac[6];
  if (g_prefs.getBytes("lastleft", mac, 6) == 6) {
    int idx = findDev(mac);
    if (idx >= 0) g_lastLeft = idx;
  }
  g_prefs.end();
}

static void saveLastLeft() {
  if (g_lastLeft < 0 || !g_devs[g_lastLeft].used) return;
  g_prefs.begin("wifighter", false);
  g_prefs.putBytes("lastleft", g_devs[g_lastLeft].mac, 6);
  g_prefs.end();
}

static void logCycle() {
  Serial.printf("[WF] cycle done probes=%u status=%s\n", g_probeCount, g_status);
}

// BLE helpers
static void bleMacNative(const NimBLEAddress& addr, uint8_t* out) {
  const uint8_t* a = addr.getNative();
  // NimBLE native is little-endian sometimes; use as-is for consistency
  memcpy(out, a, 6);
}

static uint8_t bleTag(NimBLEAdvertisedDevice* d, char* nm) {
  if (d->haveName()) {
    String n = d->getName();
    strncpy(nm, n.c_str(), 17);
    // Simple high-interest: trackers or known names
    if (n.indexOf("Tile") >= 0 || n.indexOf("AirTag") >= 0 || n.indexOf("Tracker") >= 0) return TAG_HIGH;
  }
  // Company ID checks could be added for known trackers
  return TAG_NONE;
}

// OUI lookup
static const char* ouiLookup(const uint8_t* mac) {
  char prefix[9];
  snprintf(prefix, sizeof(prefix), "%02X:%02X:%02X", mac[0], mac[1], mac[2]);
  for (int i = 0; i < OUI_COUNT; i++) {
    if (strncmp(ouiTable[i].prefix, prefix, 8) == 0) return ouiTable[i].name;
  }
  return "";
}
