#pragma once
#include <M5Unified.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <NimBLEDevice.h>
#include <Preferences.h>
#include "oui.h"

#define FW_VERSION "3.2.0"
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
char g_status[24] = "boot";
char g_bootErr[32] = {0};
char g_radioErr[32] = {0};
bool g_cycleErr = false;
bool g_uiForce = false;
bool g_dimmed = false;
uint32_t g_btnBDown = 0;
bool g_holdConsumed = false;
int g_bright = 80;
int g_lastLeft = -1;
int g_menuIdx = 0, g_listIdx = 0, g_listScroll = 0, g_setIdx = 0, g_detailIdx = 0;
uint32_t g_toastUntil = 0;
char g_toast[24] = {0};
uint8_t g_probeCh = 0, g_hopCh = 1;
uint16_t g_probeCount = 0;
bool g_bleStarted = false, g_bleReady = false;
Preferences g_prefs;
uint8_t g_allow[ALLOW_SLOTS][6];
int g_allowCount = 0;
int g_painted = -1;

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
    case PH_WIFI_START: case PH_WIFI_POLL: return "WiFi";
    case PH_PROBE_ARM: case PH_PROBE_CH: case PH_PROBE_DONE: return "Probe";
    case PH_BLE: return "BLE";
    case PH_FINISH: return "Done";
    default: return "Idle";
  }
}

static uint16_t phaseColor() {
  switch (g_phase) {
    case PH_WIFI_START: case PH_WIFI_POLL: return 0x07E0;
    case PH_PROBE_ARM: case PH_PROBE_CH: case PH_PROBE_DONE: return 0xFD20;
    case PH_BLE: return 0x07FF;
    default: return 0x7BEF;
  }
}

static void macFmt(const uint8_t* mac, char* out, size_t n) {
  snprintf(out, n, "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

static const char* ouiLookup(const uint8_t* mac) {
  static char buf[16];
  snprintf(buf, sizeof(buf), "%02X%02X%02X", mac[0], mac[1], mac[2]);
  return buf;
}

static bool isAllowed(const uint8_t* mac) {
  for (int i = 0; i < g_allowCount; i++) if (memcmp(g_allow[i], mac, 6) == 0) return true;
  return false;
}

static void addAllow(const uint8_t* mac) {
  if (g_allowCount >= ALLOW_SLOTS || isAllowed(mac)) return;
  memcpy(g_allow[g_allowCount++], mac, 6);
  savePrefs();
}

static void removeAllow(int idx) {
  if (idx < 0 || idx >= g_allowCount) return;
  for (int i = idx; i < g_allowCount - 1; i++) memcpy(g_allow[i], g_allow[i + 1], 6);
  g_allowCount--;
  savePrefs();
}

static void upsert(const uint8_t* mac, const char* label, int8_t rssi, Kind kind, const char* ssid, uint8_t tag) {
  if (isAllowed(mac)) return;
  int slot = -1, empty = -1, oldest = 0;
  uint32_t oldestMs = UINT32_MAX;
  for (int i = 0; i < MAX_DEV; i++) {
    if (!g_devs[i].used) { if (empty < 0) empty = i; continue; }
    if (memcmp(g_devs[i].mac, mac, 6) == 0) { slot = i; break; }
    if (g_devs[i].lastMs < oldestMs) { oldestMs = g_devs[i].lastMs; oldest = i; }
  }
  if (slot < 0) {
    slot = (empty >= 0) ? empty : oldest;
    memset(&g_devs[slot], 0, sizeof(Dev));
    memcpy(g_devs[slot].mac, mac, 6);
    g_devs[slot].used = true;
  }
  g_devs[slot].rssi = rssi;
  g_devs[slot].hits++;
  g_devs[slot].lastMs = millis();
  g_devs[slot].kind = kind;
  g_devs[slot].tag = (Tag)tag;
  g_devs[slot].left = false;
  if (label && label[0]) { strncpy(g_devs[slot].name, label, 17); g_devs[slot].name[17] = 0; }
  if (ssid && ssid[0]) { strncpy(g_devs[slot].ssid, ssid, 17); g_devs[slot].ssid[17] = 0; }
}

static void markLeft() {
  uint32_t now = millis();
  uint32_t win = (uint32_t)g_leftWinSec * 1000UL;
  int leftIdx = -1;
  uint32_t latestLeft = 0;
  for (int i = 0; i < MAX_DEV; i++) {
    if (!g_devs[i].used) continue;
    if (now - g_devs[i].lastMs > win) {
      g_devs[i].left = true;
      if (g_devs[i].lastMs > latestLeft) { latestLeft = g_devs[i].lastMs; leftIdx = i; }
    } else g_devs[i].left = false;
  }
  if (leftIdx >= 0) g_lastLeft = leftIdx;
}

static void logCycle() {
  int live = 0, left = 0, high = 0;
  for (int i = 0; i < MAX_DEV; i++) {
    if (!g_devs[i].used) continue;
    if (g_devs[i].left) left++; else live++;
    if (g_devs[i].tag == TAG_HIGH) high++;
  }
  Serial.printf("[WF] cycle live=%d left=%d high=%d probes=%u status=%s\n", live, left, high, g_probeCount, g_status);
}

static void setBootErr(const char* msg) { strncpy(g_bootErr, msg, sizeof(g_bootErr) - 1); }
static void setRadioErr(const char* msg) { strncpy(g_radioErr, msg, sizeof(g_radioErr) - 1); g_cycleErr = true; }

static void savePrefs();
static void loadPrefs() {
  g_prefs.begin("wifighter", false);
  g_wifiOn = g_prefs.getBool("wifi", true);
  g_bleOn = g_prefs.getBool("ble", true);
  g_probesOn = g_prefs.getBool("probes", true);
  g_scanPeriodSec = g_prefs.getUShort("period", 15);
  g_leftWinSec = g_prefs.getUShort("leftwin", 45);
  g_sleepOnIdle = g_prefs.getBool("sleep", false);
  g_bright = g_prefs.getUChar("bright", 80);
  g_allowCount = g_prefs.getUChar("allowN", 0);
  if (g_allowCount > ALLOW_SLOTS) g_allowCount = 0;
  for (int i = 0; i < g_allowCount; i++) {
    char key[8]; snprintf(key, sizeof(key), "a%d", i);
    g_prefs.getBytes(key, g_allow[i], 6);
  }
}

static void savePrefs() {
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
}

static void restoreLastLeftStub() { g_lastLeft = -1; }

static void noteInput() {
  g_lastInputMs = millis();
  if (g_dimmed) { g_dimmed = false; M5.Display.setBrightness(g_bright); }
}

static void tickPower() {
  if (!g_dimmed && millis() - g_lastInputMs > 15000) {
    g_dimmed = true;
    M5.Display.setBrightness(g_bright / 3);
  }
}

static void dumpSerial() {
  Serial.println("--- Device Table ---");
  for (int i = 0; i < MAX_DEV; i++) {
    if (!g_devs[i].used) continue;
    char mac[18]; macFmt(g_devs[i].mac, mac, sizeof(mac));
    Serial.printf("%s %s rssi=%d hits=%u left=%d kind=%d\n", mac,
      g_devs[i].name[0] ? g_devs[i].name : g_devs[i].ssid, g_devs[i].rssi, g_devs[i].hits, g_devs[i].left, (int)g_devs[i].kind);
  }
}

static void clearTable() {
  memset(g_devs, 0, sizeof(g_devs));
  g_lastLeft = -1;
}

static void bleMacNative(const NimBLEAddress& addr, uint8_t* mac) {
  const uint8_t* a = addr.getNative();
  for (int i = 0; i < 6; i++) mac[i] = a[5 - i];
}

static uint8_t bleTag(NimBLEAdvertisedDevice* d, char* name) {
  if (d->haveName()) { strncpy(name, d->getName().c_str(), 17); name[17] = 0; }
  if (d->haveManufacturerData()) {
    std::string md = d->getManufacturerData();
    if (md.length() >= 2) {
      uint16_t cid = md[0] | (md[1] << 8);
      if (cid == 0x004C || cid == 0x00E0 || cid == 0x0075) return TAG_HIGH;
    }
  }
  return TAG_NONE;
}

// UI stubs to be filled in wf_ui.h
static void drawSplash();
static void drawHome(bool full);
static void drawMenu(bool full);
static void render(bool force);
static void handleA();
static void handleB();
static void toast(const char* msg);
