#pragma once
// WiFighter core — device table, leftover detection, NVS prefs, power, helpers.
// Passive observation only. Authorized networks/devices only.

#include <M5Unified.h>
#include <WiFi.h>
#include <NimBLEDevice.h>
#include <Preferences.h>
#include "oui.h"

#define FW_VERSION "3.1.0"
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

// Globals
Dev g_devs[MAX_DEV] = {};
ProbeHit g_probes[PROBE_SLOTS] = {};
uint8_t g_allow[ALLOW_SLOTS][6] = {};
uint8_t g_allowUsed = 0;
int g_lastLeft = -1;
bool g_scanning = true;
Phase g_phase = PH_WAIT;
char g_status[24] = "boot";
char g_toast[32] = "";
uint32_t g_toastUntil = 0;
bool g_wifiOn = true;
bool g_bleOn = true;
bool g_probesOn = true;
uint16_t g_scanPeriodSec = 15;
uint16_t g_leftWinSec = 45;
bool g_sleepOnIdle = false;
uint32_t g_bootMs = 0;
uint32_t g_lastScan = 0;
uint32_t g_lastInputMs = 0;
int g_menuIdx = 0;
int g_listIdx = 0;
int g_listScroll = 0;
int g_setIdx = 0;
int g_detailIdx = -1;
bool g_uiForce = false;
uint8_t g_bright = 80;
char g_bootErr[32] = {0};
char g_radioErr[32] = {0};
bool g_dimmed = false;
uint32_t g_btnBDown = 0;
bool g_holdConsumed = false;
bool g_bleStarted = false;
bool g_bleReady = false;
portMUX_TYPE g_probeMux = portMUX_INITIALIZER_UNLOCKED;
Preferences g_prefs;
bool g_llDirty = false;
uint32_t g_llLastSave = 0;
uint8_t g_probeCh = 0;
uint8_t g_hopCh = 1;
uint32_t g_phaseT = 0;
int g_probeCount = 0;
bool g_cycleErr = false;

// Forward decls
static bool isAllow(const uint8_t* mac);
static void savePrefs();
static void markLeft();
static void upsert(const uint8_t* mac, const char* label, int8_t rssi, Kind kind, const char* ssid, uint8_t tag);
static void setRadioErr(const char* e);
static void logCycle();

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
    case PH_FINISH: return "fin";
    default: return "wait";
  }
}

static uint16_t phaseColor() {
  switch (g_phase) {
    case PH_WIFI_START: case PH_WIFI_POLL: return TFT_GREEN;
    case PH_PROBE_ARM: case PH_PROBE_CH: case PH_PROBE_DONE: return TFT_ORANGE;
    case PH_BLE: return TFT_CYAN;
    default: return TFT_WHITE;
  }
}

static void setBootErr(const char* e) {
  strncpy(g_bootErr, e, sizeof(g_bootErr) - 1);
  g_bootErr[sizeof(g_bootErr) - 1] = 0;
}

static void setRadioErr(const char* e) {
  strncpy(g_radioErr, e, sizeof(g_radioErr) - 1);
  g_radioErr[sizeof(g_radioErr) - 1] = 0;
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

static bool toastActive() { return millis() < g_toastUntil; }

static void noteInput() {
  g_lastInputMs = millis();
  if (g_dimmed) {
    g_dimmed = false;
    M5.Display.setBrightness(g_bright);
  }
}

static void tickPower() {
  if (!g_sleepOnIdle) return;
  if (millis() - g_lastInputMs > 30000UL && !g_dimmed) {
    g_dimmed = true;
    M5.Display.setBrightness(10);
  }
}

static void macFmt(const uint8_t* mac, char* out, size_t n) {
  snprintf(out, n, "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

static void clip(const char* in, char* out, int max) {
  int i = 0;
  while (in[i] && i < max - 1) { out[i] = in[i]; i++; }
  out[i] = 0;
}

static char kindMark(Kind k) {
  if (k == KIND_WIFI) return 'W';
  if (k == KIND_PROBE) return 'P';
  return 'B';
}

static bool isLeftStub(const Dev& d) { return d.left && d.lastMs == 0; }

static int secondsUntilScan() {
  uint32_t period = (uint32_t)g_scanPeriodSec * 1000UL;
  uint32_t elapsed = millis() - g_lastScan;
  if (elapsed >= period) return 0;
  return (int)((period - elapsed) / 1000UL);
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
  for (int i = 0; i < PROBE_SLOTS; i++) if (g_probes[i].used) n++;
  return n;
}

static int countAlerts() {
  int n = 0;
  for (int i = 0; i < MAX_DEV; i++) if (g_devs[i].used && (g_devs[i].left || g_devs[i].tag == TAG_HIGH)) n++;
  return n;
}

static bool isAllow(const uint8_t* mac) {
  for (int i = 0; i < g_allowUsed; i++) {
    if (memcmp(g_allow[i], mac, 6) == 0) return true;
  }
  return false;
}

static bool addAllow(const uint8_t* mac) {
  if (isAllow(mac) || g_allowUsed >= ALLOW_SLOTS) return false;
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

static int findDev(const uint8_t* mac) {
  for (int i = 0; i < MAX_DEV; i++) {
    if (g_devs[i].used && memcmp(g_devs[i].mac, mac, 6) == 0) return i;
  }
  return -1;
}

static int freeSlot() {
  for (int i = 0; i < MAX_DEV; i++) if (!g_devs[i].used) return i;
  return -1;
}

static void upsert(const uint8_t* mac, const char* label, int8_t rssi, Kind kind, const char* ssid, uint8_t tag) {
  if (isAllow(mac)) return;
  int idx = findDev(mac);
  if (idx < 0) {
    idx = freeSlot();
    if (idx < 0) return;  // full
    memset(&g_devs[idx], 0, sizeof(Dev));
    memcpy(g_devs[idx].mac, mac, 6);
    g_devs[idx].used = true;
  }
  Dev& d = g_devs[idx];
  d.rssi = rssi;
  d.hits++;
  d.lastMs = millis();
  d.left = false;
  d.kind = kind;
  if (tag > d.tag) d.tag = (Tag)tag;
  if (ssid && ssid[0]) strncpy(d.ssid, ssid, 17);
  if (label && label[0] && !d.name[0]) strncpy(d.name, label, 17);
}

static void markLeft() {
  uint32_t now = millis();
  uint32_t win = (uint32_t)g_leftWinSec * 1000UL;
  for (int i = 0; i < MAX_DEV; i++) {
    if (!g_devs[i].used || g_devs[i].left) continue;
    if (now - g_devs[i].lastMs > win) {
      g_devs[i].left = true;
      g_lastLeft = i;
      g_llDirty = true;
    }
  }
  if (g_llDirty && now - g_llLastSave > LL_SAVE_MIN_MS) {
    // rate-limited NVS save of last left
    g_prefs.putBytes("llmac", g_devs[g_lastLeft].mac, 6);
    g_prefs.putBool("llvalid", true);
    g_llLastSave = now;
    g_llDirty = false;
  }
}

static void restoreLastLeftStub() {
  if (!g_prefs.getBool("llvalid", false)) return;
  uint8_t mac[6];
  if (g_prefs.getBytes("llmac", mac, 6) != 6) return;
  int idx = freeSlot();
  if (idx < 0) return;
  memset(&g_devs[idx], 0, sizeof(Dev));
  memcpy(g_devs[idx].mac, mac, 6);
  g_devs[idx].used = true;
  g_devs[idx].left = true;
  g_devs[idx].lastMs = 0;  // stub marker
  g_lastLeft = idx;
}

static void loadPrefs() {
  g_prefs.begin("wifighter", false);
  g_wifiOn = g_prefs.getBool("wifi", true);
  g_bleOn = g_prefs.getBool("ble", true);
  g_probesOn = g_prefs.getBool("probes", true);
  g_scanPeriodSec = g_prefs.getUShort("period", 15);
  g_leftWinSec = g_prefs.getUShort("leftwin", 45);
  g_sleepOnIdle = g_prefs.getBool("sleep", false);
  g_allowUsed = g_prefs.getUChar("allown", 0);
  if (g_allowUsed > ALLOW_SLOTS) g_allowUsed = 0;
  g_prefs.getBytes("allow", g_allow, sizeof(g_allow));
}

static void savePrefs() {
  g_prefs.putBool("wifi", g_wifiOn);
  g_prefs.putBool("ble", g_bleOn);
  g_prefs.putBool("probes", g_probesOn);
  g_prefs.putUShort("period", g_scanPeriodSec);
  g_prefs.putUShort("leftwin", g_leftWinSec);
  g_prefs.putBool("sleep", g_sleepOnIdle);
  g_prefs.putUChar("allown", g_allowUsed);
  g_prefs.putBytes("allow", g_allow, sizeof(g_allow));
}

static void dumpSerial() {
  Serial.println("--- WiFighter device table ---");
  for (int i = 0; i < MAX_DEV; i++) {
    if (!g_devs[i].used) continue;
    char mac[18];
    macFmt(g_devs[i].mac, mac, sizeof(mac));
    Serial.printf("%c %s rssi=%d hits=%u left=%d tag=%d %s\n",
                  kindMark(g_devs[i].kind), mac, g_devs[i].rssi, g_devs[i].hits,
                  g_devs[i].left, (int)g_devs[i].tag,
                  g_devs[i].ssid[0] ? g_devs[i].ssid : g_devs[i].name);
  }
  Serial.println("--- end ---");
}

static void logCycle() {
  Serial.printf("[WF] cycle phase=%s devs=%d left=%d\n", phaseLabel(), countUsed(), countLeft());
}

// BLE helpers used by scan
static void bleMacNative(const NimBLEAddress& addr, uint8_t* mac) {
  const uint8_t* p = addr.getNative();
  // NimBLE native is little-endian; reverse for display order if needed
  for (int i = 0; i < 6; i++) mac[i] = p[5 - i];
}

static uint8_t bleTag(NimBLEAdvertisedDevice* d, char* nm) {
  if (d->haveName()) {
    std::string n = d->getName();
    strncpy(nm, n.c_str(), 17);
    nm[17] = 0;
  }
  // Simple high-interest tags for common trackers (extend as needed)
  if (d->haveManufacturerData()) {
    std::string md = d->getManufacturerData();
    if (md.length() >= 2) {
      uint16_t cid = md[0] | (md[1] << 8);
      if (cid == 0x004C || cid == 0x00E0 || cid == 0x0075) return TAG_HIGH;  // Apple, Google, Samsung trackers-ish
    }
  }
  return TAG_NONE;
}

// Call markLeft periodically from scan finish
static void finishCycle() {
  markLeft();
  logCycle();
  g_phase = PH_WAIT;
  g_lastScan = millis();
  g_radioErr[0] = 0;
}
