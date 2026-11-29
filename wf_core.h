#pragma once
// WiFighter core — device table, NVS prefs, leftover detection, helpers.
// Passive listen-only. Authorized use only.

#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <NimBLEDevice.h>
#include "oui.h"

#define FW_VERSION "2.3.0"
#define MAX_DEV 28
#define PROBE_SLOTS 12
#define ALLOW_SLOTS 6
#define WIFI_PASSIVE_MS_PER_CH 250
#define BLE_SCAN_MS 2500
#define LL_SAVE_MIN_MS 60000UL

enum Screen {
  SCR_HOME,
  SCR_MENU,
  SCR_DEVICES,
  SCR_ALERTS,
  SCR_ALLOW,
  SCR_SETTINGS,
  SCR_DETAIL,
  SCR_CONFIRM,
  SCR_ABOUT
};

enum Phase {
  PH_WAIT,
  PH_WIFI_START,
  PH_WIFI_POLL,
  PH_PROBE_ARM,
  PH_PROBE_CH,
  PH_PROBE_DONE,
  PH_BLE,
  PH_FINISH
};

enum Kind { KIND_WIFI = 0, KIND_PROBE = 1, KIND_BLE = 2 };
enum Tag { TAG_NONE = 0, TAG_TRACKER = 1, TAG_HIGH = 2 };

struct Dev {
  bool used;
  bool left;
  uint8_t mac[6];
  char ssid[18];
  char name[18];
  int8_t rssi;
  uint16_t hits;
  Kind kind;
  Tag tag;
  uint32_t lastMs;
};

struct ProbeHit {
  bool used;
  uint8_t mac[6];
  char ssid[18];
  int8_t rssi;
};

// Globals
Dev g_devs[MAX_DEV] = {};
ProbeHit g_probes[PROBE_SLOTS] = {};
uint8_t g_allow[ALLOW_SLOTS][6] = {};
uint8_t g_allowUsed = 0;
int g_lastLeft = -1;
bool g_scanning = true;
Phase g_phase = PH_WAIT;
char g_status[24] = "boot";
bool g_wifiOn = true, g_bleOn = true, g_probesOn = true;
uint16_t g_scanPeriodSec = 15;
uint16_t g_leftWinSec = 45;
bool g_sleepOnIdle = false;
Screen g_screen = SCR_HOME;
int g_menuIdx = 0;
int g_listIdx = 0, g_listScroll = 0;
int g_setIdx = 0;
int g_detailIdx = 0;
uint32_t g_lastScan = 0;
uint32_t g_bootMs = 0, g_lastInputMs = 0;
char g_bootErr[32] = {0};
char g_radioErr[32] = {0};
bool g_cycleErr = false;
bool g_uiForce = false;
uint8_t g_bright = 80;
bool g_dimmed = false;
uint32_t g_btnBDown = 0;
bool g_holdConsumed = false;
char g_toast[32] = {0};
uint32_t g_toastUntil = 0;
Preferences g_prefs;
portMUX_TYPE g_probeMux = portMUX_INITIALIZER_UNLOCKED;
bool g_bleReady = false;
bool g_bleStarted = false;
uint32_t g_phaseT = 0;
uint8_t g_probeCh = 0;
uint8_t g_hopCh = 1;
uint8_t g_probeCount = 0;
bool g_llDirty = false;
uint32_t g_llLastSave = 0;

// Forward decls
static bool isAllow(const uint8_t* mac);
static void savePrefs();

// Helpers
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
    default: return "idle";
  }
}

static void setBootErr(const char* e) {
  strncpy(g_bootErr, e, sizeof(g_bootErr) - 1);
  g_bootErr[sizeof(g_bootErr) - 1] = 0;
}

static void setRadioErr(const char* e) {
  strncpy(g_radioErr, e, sizeof(g_radioErr) - 1);
  g_radioErr[sizeof(g_radioErr) - 1] = 0;
  g_cycleErr = true;
}

static const char* activeErr() {
  if (g_bootErr[0]) return g_bootErr;
  if (g_radioErr[0]) return g_radioErr;
  return nullptr;
}

static void toast(const char* msg) {
  strncpy(g_toast, msg, sizeof(g_toast) - 1);
  g_toast[sizeof(g_toast) - 1] = 0;
  g_toastUntil = millis() + 1500;
}

static bool toastActive() {
  return millis() < g_toastUntil;
}

static void noteInput() {
  g_lastInputMs = millis();
  if (g_dimmed) {
    g_dimmed = false;
    M5.Display.setBrightness(g_bright);
  }
}

static void macFmt(const uint8_t* m, char* out, size_t n) {
  snprintf(out, n, "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
}

static void clip(const char* in, char* out, int max) {
  int i = 0;
  for (; i < max - 1 && in[i]; i++) out[i] = in[i];
  out[i] = 0;
}

static char kindMark(Kind k) {
  if (k == KIND_WIFI) return 'W';
  if (k == KIND_PROBE) return 'P';
  return 'B';
}

static bool isLeftStub(const Dev& d) {
  return d.left && d.lastMs == 0;
}

static const char* ouiLookup(const uint8_t* mac) {
  char prefix[9];
  snprintf(prefix, sizeof(prefix), "%02X:%02X:%02X", mac[0], mac[1], mac[2]);
  for (int i = 0; i < OUI_COUNT; i++) {
    if (strncmp(ouiTable[i].prefix, prefix, 8) == 0) return ouiTable[i].name;
  }
  return nullptr;
}

static int findDev(const uint8_t* mac) {
  for (int i = 0; i < MAX_DEV; i++) {
    if (g_devs[i].used && memcmp(g_devs[i].mac, mac, 6) == 0) return i;
  }
  return -1;
}

static int freeSlot() {
  for (int i = 0; i < MAX_DEV; i++) if (!g_devs[i].used) return i;
  int oldest = 0;
  for (int i = 1; i < MAX_DEV; i++) if (g_devs[i].lastMs < g_devs[oldest].lastMs) oldest = i;
  return oldest;
}

static void upsert(const uint8_t* mac, const char* name, int8_t rssi, Kind kind, const char* ssid, uint8_t tag) {
  if (isAllow(mac)) return;
  int i = findDev(mac);
  if (i < 0) i = freeSlot();
  Dev& d = g_devs[i];
  bool wasLeft = d.used && d.left;
  memcpy(d.mac, mac, 6);
  d.used = true;
  d.rssi = rssi;
  d.hits++;
  d.kind = kind;
  d.tag = (Tag)tag;
  d.lastMs = millis();
  d.left = false;
  if (ssid && ssid[0]) strncpy(d.ssid, ssid, 17);
  if (name && name[0]) strncpy(d.name, name, 17);
  if (wasLeft) g_llDirty = true;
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
        g_llDirty = true;
      }
      if (g_devs[i].lastMs > newestMs) {
        newestMs = g_devs[i].lastMs;
        newestLeft = i;
      }
    }
  }
  if (newestLeft >= 0) g_lastLeft = newestLeft;
}

static int countUsed() {
  int n = 0;
  for (int i = 0; i < MAX_DEV; i++) if (g_devs[i].used) n++;
  return n;
}

static int countLive() {
  int n = 0;
  for (int i = 0; i < MAX_DEV; i++) if (g_devs[i].used && !g_devs[i].left) n++;
  return n;
}

static int countLeft() {
  int n = 0;
  for (int i = 0; i < MAX_DEV; i++) if (g_devs[i].used && g_devs[i].left) n++;
  return n;
}

static int countHigh() {
  int n = 0;
  for (int i = 0; i < MAX_DEV; i++) if (g_devs[i].used && g_devs[i].tag == TAG_HIGH) n++;
  return n;
}

static int countProbe() {
  int n = 0;
  for (int i = 0; i < MAX_DEV; i++) if (g_devs[i].used && g_devs[i].kind == KIND_PROBE) n++;
  return n;
}

static int countAlerts() {
  int n = 0;
  for (int i = 0; i < MAX_DEV; i++) if (g_devs[i].used && (g_devs[i].left || g_devs[i].tag == TAG_HIGH)) n++;
  return n;
}

static int secondsUntilScan() {
  uint32_t period = (uint32_t)g_scanPeriodSec * 1000UL;
  uint32_t elapsed = millis() - g_lastScan;
  if (elapsed >= period) return 0;
  return (period - elapsed) / 1000;
}

static bool isAllow(const uint8_t* mac) {
  for (int i = 0; i < g_allowUsed; i++) if (memcmp(g_allow[i], mac, 6) == 0) return true;
  return false;
}

static bool addAllow(const uint8_t* mac) {
  if (isAllow(mac)) return false;
  if (g_allowUsed >= ALLOW_SLOTS) return false;
  memcpy(g_allow[g_allowUsed], mac, 6);
  g_allowUsed++;
  savePrefs();
  return true;
}

static void removeAllow(int idx) {
  if (idx < 0 || idx >= g_allowUsed) return;
  for (int i = idx; i < g_allowUsed - 1; i++) memcpy(g_allow[i], g_allow[i + 1], 6);
  g_allowUsed--;
  savePrefs();
}

static void loadPrefs() {
  g_prefs.begin("wifighter", false);
  g_wifiOn = g_prefs.getBool("wifi", true);
  g_bleOn = g_prefs.getBool("ble", true);
  g_probesOn = g_prefs.getBool("probe", true);
  g_scanPeriodSec = g_prefs.getUShort("period", 15);
  g_leftWinSec = g_prefs.getUShort("leftwin", 45);
  g_sleepOnIdle = g_prefs.getBool("sleep", false);
  g_allowUsed = g_prefs.getUChar("allown", 0);
  if (g_allowUsed > ALLOW_SLOTS) g_allowUsed = ALLOW_SLOTS;
  for (int i = 0; i < g_allowUsed; i++) {
    char key[8];
    snprintf(key, sizeof(key), "a%d", i);
    g_prefs.getBytes(key, g_allow[i], 6);
  }
}

static void savePrefs() {
  g_prefs.putBool("wifi", g_wifiOn);
  g_prefs.putBool("ble", g_bleOn);
  g_prefs.putBool("probe", g_probesOn);
  g_prefs.putUShort("period", g_scanPeriodSec);
  g_prefs.putUShort("leftwin", g_leftWinSec);
  g_prefs.putBool("sleep", g_sleepOnIdle);
  g_prefs.putUChar("allown", g_allowUsed);
  for (int i = 0; i < g_allowUsed; i++) {
    char key[8];
    snprintf(key, sizeof(key), "a%d", i);
    g_prefs.putBytes(key, g_allow[i], 6);
  }
}

static void restoreLastLeftStub() {
  if (g_prefs.getBool("llvalid", false)) {
    uint8_t mac[6];
    g_prefs.getBytes("llmac", mac, 6);
    int i = freeSlot();
    Dev& d = g_devs[i];
    memcpy(d.mac, mac, 6);
    d.used = true;
    d.left = true;
    d.lastMs = 0;
    d.kind = (Kind)g_prefs.getUChar("llkind", 0);
    char tmp[18] = {0};
    g_prefs.getString("llssid", tmp, sizeof(tmp));
    strncpy(d.ssid, tmp, 17);
    g_lastLeft = i;
  }
}

static void saveLastLeft() {
  if (!g_llDirty || millis() - g_llLastSave < LL_SAVE_MIN_MS) return;
  if (g_lastLeft >= 0 && g_devs[g_lastLeft].used && g_devs[g_lastLeft].left) {
    Dev& d = g_devs[g_lastLeft];
    g_prefs.putBytes("llmac", d.mac, 6);
    g_prefs.putUChar("llkind", (uint8_t)d.kind);
    g_prefs.putString("llssid", d.ssid);
    g_prefs.putBool("llvalid", true);
    g_llDirty = false;
    g_llLastSave = millis();
  }
}

static void tickPower() {
  if (g_sleepOnIdle && millis() - g_lastInputMs > 120000UL && g_phase == PH_WAIT) {
    saveLastLeft();
    M5.Power.deepSleep();
  }
  if (!g_dimmed && millis() - g_lastInputMs > 30000UL) {
    g_dimmed = true;
    M5.Display.setBrightness(20);
  }
  saveLastLeft();
}

static void dumpSerial() {
  Serial.println("--- WiFighter device table ---");
  for (int i = 0; i < MAX_DEV; i++) {
    if (!g_devs[i].used) continue;
    char mac[18];
    macFmt(g_devs[i].mac, mac, sizeof(mac));
    Serial.printf("%s rssi=%d hits=%u left=%d tag=%d ssid=%s name=%s\n",
                  mac, g_devs[i].rssi, g_devs[i].hits, g_devs[i].left, (int)g_devs[i].tag,
                  g_devs[i].ssid, g_devs[i].name);
  }
  Serial.println("--- end ---");
}

static void logCycle() {
  Serial.printf("[WF] cycle done used=%d left=%d probes=%u\n", countUsed(), countLeft(), (unsigned)g_probeCount);
}

static void bleMacNative(const NimBLEAddress& addr, uint8_t* mac) {
  const uint8_t* p = addr.getNative();
  for (int i = 0; i < 6; i++) mac[i] = p[5 - i];
}

static uint8_t bleTag(NimBLEAdvertisedDevice* d, char* nm) {
  if (d->haveName()) {
    String n = d->getName();
    strncpy(nm, n.c_str(), 17);
    nm[17] = 0;
  }
  if (d->haveManufacturerData()) {
    std::string md = d->getManufacturerData();
    if (md.size() >= 2) {
      uint16_t company = md[0] | (md[1] << 8);
      if (company == 0x004C || company == 0x0075) return TAG_TRACKER;
    }
  }
  if (d->getRSSI() > -50) return TAG_HIGH;
  return TAG_NONE;
}
