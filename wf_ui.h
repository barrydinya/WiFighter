#pragma once
// WiFighter UI — Home, Menu, lists, detail, settings for M5StickC Plus / Plus2.
// Passive observation only. Authorized use only.
// Buttons: A = next / cycle / toggle    B = select / enter / back (short)
// Long B = Home (handled in .ino)

#include "wf_core.h"

Screen g_screen = SCR_HOME;

static const char* menuItems[] = {
  "Devices",
  "Alerts",
  "Allowlist",
  "Settings",
  "About",
  "Home"
};
static const int MENU_COUNT = 6;

static const char* setItems[] = {
  "WiFi scan",
  "BLE scan",
  "Probe hop",
  "Scan period",
  "Left window",
  "Idle sleep",
  "Brightness",
  "Dump serial",
  "Back"
};
static const int SET_COUNT = 9;

static const char* ouiLookup(const uint8_t* mac) {
  char prefix[9];
  snprintf(prefix, sizeof(prefix), "%02X:%02X:%02X", mac[0], mac[1], mac[2]);
  for (int i = 0; i < OUI_COUNT; i++) {
    if (strncmp(ouiTable[i].prefix, prefix, 8) == 0) return ouiTable[i].name;
  }
  return "Unknown";
}

static int collectDevs(int* idxs, int max, bool alertsOnly) {
  int n = 0;
  for (int i = 0; i < MAX_DEV && n < max; i++) {
    if (!g_devs[i].used) continue;
    if (alertsOnly && !(g_devs[i].left || g_devs[i].tag == TAG_HIGH)) continue;
    idxs[n++] = i;
  }
  // Prioritize left devices (most recent leftovers first)
  for (int a = 0; a < n - 1; a++) {
    for (int b = a + 1; b < n; b++) {
      bool aLeft = g_devs[idxs[a]].left;
      bool bLeft = g_devs[idxs[b]].left;
      if (bLeft && !aLeft) {
        int tmp = idxs[a]; idxs[a] = idxs[b]; idxs[b] = tmp;
      } else if (aLeft == bLeft && g_devs[idxs[b]].lastMs > g_devs[idxs[a]].lastMs) {
        int tmp = idxs[a]; idxs[a] = idxs[b]; idxs[b] = tmp;
      }
    }
  }
  return n;
}

static void drawHeader(const char* title) {
  M5.Display.fillRect(0, 0, M5.Display.width(), 16, TFT_NAVY);
  M5.Display.setTextColor(TFT_WHITE, TFT_NAVY);
  M5.Display.setTextSize(1);
  M5.Display.setCursor(2, 4);
  M5.Display.print(title);
  int bat = M5.Power.getBatteryLevel();
  char b[8];
  snprintf(b, sizeof(b), "%d%%", bat);
  M5.Display.setCursor(M5.Display.width() - 28, 4);
  M5.Display.print(b);
}

static void drawFooter(const char* left, const char* right) {
  int h = M5.Display.height();
  M5.Display.fillRect(0, h - 14, M5.Display.width(), 14, TFT_DARKGREY);
  M5.Display.setTextColor(TFT_WHITE, TFT_DARKGREY);
  M5.Display.setTextSize(1);
  M5.Display.setCursor(2, h - 11);
  M5.Display.print(left);
  int rw = M5.Display.textWidth(right);
  M5.Display.setCursor(M5.Display.width() - rw - 2, h - 11);
  M5.Display.print(right);
}

void drawSplash() {
  M5.Display.fillScreen(TFT_BLACK);
  M5.Display.setTextColor(TFT_CYAN);
  M5.Display.setTextSize(2);
  int w = M5.Display.textWidth("WiFighter");
  M5.Display.setCursor((M5.Display.width() - w) / 2, 40);
  M5.Display.print("WiFighter");
  M5.Display.setTextSize(1);
  M5.Display.setTextColor(TFT_WHITE);
  M5.Display.setCursor(50, 75);
  M5.Display.print("passive leftover tracker");
  M5.Display.setCursor(70, 95);
  M5.Display.print(FW_VERSION);
  M5.Display.setCursor(40, 115);
  M5.Display.print("Authorized use only");
}

void drawHome(bool force) {
  if (!force && !g_uiForce) return;
  M5.Display.fillScreen(TFT_BLACK);
  drawHeader("WiFighter");

  M5.Display.setTextColor(TFT_WHITE);
  M5.Display.setTextSize(1);
  int y = 18;

  // Phase colored bar + label
  uint16_t pc = phaseColor();
  M5.Display.fillRect(2, y, 236, 10, TFT_DARKGREY);
  M5.Display.fillRect(2, y, 70, 10, pc);
  M5.Display.setCursor(78, y + 1);
  M5.Display.setTextColor(pc);
  M5.Display.print(phaseLabel());
  M5.Display.setTextColor(TFT_WHITE);
  char up[16];
  uint32_t upsec = (millis() - g_bootMs) / 1000;
  snprintf(up, sizeof(up), "%lum", upsec / 60);
  M5.Display.setCursor(180, y + 1);
  M5.Display.print(up);
  y += 14;

  // Count tiles row
  auto tile = [&](int x, const char* lab, int val, uint16_t col) {
    M5.Display.fillRect(x, y, 56, 22, col);
    M5.Display.setTextColor(TFT_BLACK, col);
    M5.Display.setCursor(x + 2, y + 2);
    M5.Display.print(lab);
    M5.Display.setCursor(x + 2, y + 12);
    M5.Display.printf("%d", val);
  };
  tile(2, "LIVE", countLive(), TFT_GREEN);
  tile(62, "LEFT", countLeft(), TFT_ORANGE);
  tile(122, "HIGH", countHigh(), TFT_YELLOW);
  tile(182, "TOT", countUsed(), TFT_CYAN);
  y += 26;

  // Scan progress bar
  int sec = secondsUntilScan();
  int period = g_scanPeriodSec;
  int prog = period > 0 ? ((period - sec) * 232) / period : 0;
  if (prog < 0) prog = 0;
  if (prog > 232) prog = 232;
  M5.Display.setCursor(2, y);
  if (g_scanning) M5.Display.printf("Next: %ds", sec);
  else M5.Display.print("Paused");
  y += 10;
  M5.Display.drawRect(2, y, 236, 8, TFT_WHITE);
  M5.Display.fillRect(3, y + 1, prog, 6, TFT_GREEN);
  y += 12;

  // Last left
  M5.Display.setCursor(2, y);
  if (g_lastLeft >= 0 && g_devs[g_lastLeft].used) {
    char mac[18];
    macFmt(g_devs[g_lastLeft].mac, mac, sizeof(mac));
    const char* lbl = g_devs[g_lastLeft].ssid[0] ? g_devs[g_lastLeft].ssid :
                      (g_devs[g_lastLeft].name[0] ? g_devs[g_lastLeft].name : mac);
    M5.Display.printf("Last L: %c %.16s", kindMark(g_devs[g_lastLeft].kind), lbl);
  } else {
    M5.Display.print("Last left: none");
  }
  y += 12;

  // Radios
  M5.Display.setCursor(2, y);
  M5.Display.printf("W:%s B:%s P:%s",
                    g_wifiOn ? "ON" : "OFF",
                    g_bleOn ? "ON" : "OFF",
                    g_probesOn ? "ON" : "OFF");

  // Error banner if any
  const char* err = activeErr();
  if (err) {
    M5.Display.fillRect(0, 108, 240, 14, TFT_RED);
    M5.Display.setTextColor(TFT_WHITE, TFT_RED);
    M5.Display.setCursor(2, 110);
    M5.Display.print(err);
  }

  if (toastActive()) {
    M5.Display.fillRect(0, 94, 240, 14, TFT_ORANGE);
    M5.Display.setTextColor(TFT_BLACK, TFT_ORANGE);
    M5.Display.setCursor(2, 96);
    M5.Display.print(g_toast);
  }

  drawFooter("A menu", "B force");
}

static void drawMenu() {
  M5.Display.fillScreen(TFT_BLACK);
  drawHeader("Menu");
  int y = 20;
  for (int i = 0; i < MENU_COUNT; i++) {
    if (i == g_menuIdx) {
      M5.Display.fillRect(0, y - 1, M5.Display.width(), 14, TFT_BLUE);
      M5.Display.setTextColor(TFT_WHITE, TFT_BLUE);
    } else {
      M5.Display.setTextColor(TFT_WHITE);
    }
    M5.Display.setCursor(4, y);
    M5.Display.print(menuItems[i]);
    // Live counts on right for relevant items
    char cnt[8] = "";
    if (i == 0) snprintf(cnt, sizeof(cnt), "%d", countUsed());
    else if (i == 1) snprintf(cnt, sizeof(cnt), "%d", countAlerts());
    else if (i == 2) snprintf(cnt, sizeof(cnt), "%d", g_allowUsed);
    if (cnt[0]) {
      int cw = M5.Display.textWidth(cnt);
      M5.Display.setCursor(M5.Display.width() - cw - 4, y);
      M5.Display.print(cnt);
    }
    y += 14;
  }
  drawFooter("A: next", "B: select");
}

static void drawDevList(bool alertsOnly) {
  M5.Display.fillScreen(TFT_BLACK);
  drawHeader(alertsOnly ? "Alerts" : "Devices");
  int idxs[MAX_DEV];
  int n = collectDevs(idxs, MAX_DEV, alertsOnly);
  if (n == 0) {
    M5.Display.setCursor(10, 50);
    M5.Display.print("No devices yet");
    drawFooter("A: refresh", "B: back");
    return;
  }
  if (g_listIdx >= n) g_listIdx = n - 1;
  if (g_listIdx < 0) g_listIdx = 0;
  int visible = 6;
  if (g_listIdx < g_listScroll) g_listScroll = g_listIdx;
  if (g_listIdx >= g_listScroll + visible) g_listScroll = g_listIdx - visible + 1;
  int y = 20;
  for (int v = 0; v < visible && (g_listScroll + v) < n; v++) {
    int idx = idxs[g_listScroll + v];
    Dev& d = g_devs[idx];
    bool sel = (g_listScroll + v) == g_listIdx;
    if (sel) {
      M5.Display.fillRect(0, y - 1, M5.Display.width(), 14, TFT_BLUE);
      M5.Display.setTextColor(TFT_WHITE, TFT_BLUE);
    } else {
      M5.Display.setTextColor(d.left ? TFT_ORANGE : (d.tag == TAG_HIGH ? TFT_YELLOW : TFT_WHITE));
    }
    char mac[18];
    macFmt(d.mac, mac, sizeof(mac));
    const char* lbl = d.ssid[0] ? d.ssid : (d.name[0] ? d.name : mac);
    char line[48];
    snprintf(line, sizeof(line), "%c %s %d", kindMark(d.kind), lbl, d.rssi);
    M5.Display.setCursor(2, y);
    M5.Display.print(line);
    y += 14;
  }
  drawFooter("A: next", "B: detail");
}

static void drawAllow() {
  M5.Display.fillScreen(TFT_BLACK);
  drawHeader("Allow List");
  if (g_allowUsed == 0) {
    M5.Display.setCursor(10, 50);
    M5.Display.print("Empty (ignore these MACs)");
    drawFooter("A: -", "B: back");
    return;
  }
  int y = 22;
  for (int i = 0; i < g_allowUsed; i++) {
    bool sel = (i == g_listIdx);
    if (sel) {
      M5.Display.fillRect(0, y - 1, M5.Display.width(), 14, TFT_BLUE);
      M5.Display.setTextColor(TFT_WHITE, TFT_BLUE);
    } else {
      M5.Display.setTextColor(TFT_WHITE);
    }
    char mac[18];
    macFmt(g_allow[i], mac, sizeof(mac));
    M5.Display.setCursor(4, y);
    M5.Display.print(mac);
    y += 14;
  }
  drawFooter("A: next", "B: remove");
}

static void drawSettings() {
  M5.Display.fillScreen(TFT_BLACK);
  drawHeader("Settings");
  int y = 20;
  for (int i = 0; i < SET_COUNT; i++) {
    if (i == g_setIdx) {
      M5.Display.fillRect(0, y - 1, M5.Display.width(), 14, TFT_BLUE);
      M5.Display.setTextColor(TFT_WHITE, TFT_BLUE);
    } else {
      M5.Display.setTextColor(TFT_WHITE);
    }
    M5.Display.setCursor(2, y);
    M5.Display.print(setItems[i]);
    char val[16] = "";
    if (i == 0) snprintf(val, sizeof(val), "%s", g_wifiOn ? "ON" : "OFF");
    else if (i == 1) snprintf(val, sizeof(val), "%s", g_bleOn ? "ON" : "OFF");
    else if (i == 2) snprintf(val, sizeof(val), "%s", g_probesOn ? "ON" : "OFF");
    else if (i == 3) snprintf(val, sizeof(val), "%ds", g_scanPeriodSec);
    else if (i == 4) snprintf(val, sizeof(val), "%ds", g_leftWinSec);
    else if (i == 5) snprintf(val, sizeof(val), "%s", g_sleepOnIdle ? "ON" : "OFF");
    else if (i == 6) snprintf(val, sizeof(val), "%d", g_bright);
    if (val[0]) {
      int vw = M5.Display.textWidth(val);
      M5.Display.setCursor(M5.Display.width() - vw - 4, y);
      M5.Display.print(val);
    }
    y += 14;
  }
  drawFooter("A: next", "B: change");
}

static void drawDetail() {
  if (g_detailIdx < 0 || g_detailIdx >= MAX_DEV || !g_devs[g_detailIdx].used) {
    g_screen = SCR_DEVICES;
    return;
  }
  Dev& d = g_devs[g_detailIdx];
  M5.Display.fillScreen(TFT_BLACK);
  drawHeader("Device Detail");
  char mac[18];
  macFmt(d.mac, mac, sizeof(mac));
  int y = 20;
  M5.Display.setTextColor(TFT_WHITE);
  M5.Display.setCursor(2, y); M5.Display.print("MAC: "); M5.Display.print(mac); y += 12;
  M5.Display.setCursor(2, y); M5.Display.printf("Vendor: %s", ouiLookup(d.mac)); y += 12;
  M5.Display.setCursor(2, y); M5.Display.printf("Kind: %c  RSSI: %d", kindMark(d.kind), d.rssi); y += 12;
  M5.Display.setCursor(2, y); M5.Display.printf("Hits: %u  Tag: %s", d.hits, d.tag == TAG_HIGH ? "HIGH" : "none"); y += 12;
  const char* lbl = d.ssid[0] ? d.ssid : (d.name[0] ? d.name : "-");
  M5.Display.setCursor(2, y); M5.Display.printf("Label: %s", lbl); y += 12;
  M5.Display.setCursor(2, y); M5.Display.printf("Left: %s", d.left ? "YES" : "no"); y += 12;
  if (isLeftStub(d)) {
    M5.Display.setCursor(2, y); M5.Display.print("(restored stub)"); y += 12;
  }
  drawFooter("A: add allow", "B: back");
}

static void drawAbout() {
  M5.Display.fillScreen(TFT_BLACK);
  drawHeader("About");
  int y = 22;
  M5.Display.setTextColor(TFT_CYAN);
  M5.Display.setCursor(2, y); M5.Display.print("WiFighter "); M5.Display.print(FW_VERSION); y += 14;
  M5.Display.setTextColor(TFT_WHITE);
  M5.Display.setCursor(2, y); M5.Display.print(boardLabel()); y += 12;
  M5.Display.setCursor(2, y); M5.Display.print("Passive BLE+WiFi tracker"); y += 12;
  M5.Display.setCursor(2, y); M5.Display.print("No deauth / injection"); y += 12;
  M5.Display.setCursor(2, y); M5.Display.print("Authorized networks only"); y += 12;
  M5.Display.setCursor(2, y); M5.Display.print("M5StickC Plus / Plus2"); y += 12;
  drawFooter("A: -", "B: back");
}

void render(bool force) {
  if (!force && !g_uiForce) return;
  switch (g_screen) {
    case SCR_HOME: drawHome(true); break;
    case SCR_MENU: drawMenu(); break;
    case SCR_DEVICES: drawDevList(false); break;
    case SCR_ALERTS: drawDevList(true); break;
    case SCR_ALLOW: drawAllow(); break;
    case SCR_SETTINGS: drawSettings(); break;
    case SCR_DETAIL: drawDetail(); break;
    case SCR_ABOUT: drawAbout(); break;
    default: drawHome(true); break;
  }
  g_uiForce = false;
}

void handleA() {
  switch (g_screen) {
    case SCR_HOME:
      g_screen = SCR_MENU;
      g_menuIdx = 0;
      break;
    case SCR_MENU:
      g_menuIdx = (g_menuIdx + 1) % MENU_COUNT;
      break;
    case SCR_DEVICES:
    case SCR_ALERTS: {
      int idxs[MAX_DEV];
      int n = collectDevs(idxs, MAX_DEV, g_screen == SCR_ALERTS);
      if (n > 0) g_listIdx = (g_listIdx + 1) % n;
      break;
    }
    case SCR_ALLOW:
      if (g_allowUsed > 0) g_listIdx = (g_listIdx + 1) % g_allowUsed;
      break;
    case SCR_SETTINGS:
      g_setIdx = (g_setIdx + 1) % SET_COUNT;
      break;
    case SCR_DETAIL:
      if (g_detailIdx >= 0 && addAllow(g_devs[g_detailIdx].mac)) {
        toast("Added to allow");
      } else {
        toast("Already / full");
      }
      break;
    default: break;
  }
  g_uiForce = true;
}

void handleB() {
  switch (g_screen) {
    case SCR_HOME:
      // force a scan cycle soon
      g_lastScan = millis() - ((uint32_t)g_scanPeriodSec * 1000UL) - 100;
      toast("Scan forced");
      break;
    case SCR_MENU:
      switch (g_menuIdx) {
        case 0: g_screen = SCR_DEVICES; g_listIdx = 0; g_listScroll = 0; break;
        case 1: g_screen = SCR_ALERTS; g_listIdx = 0; g_listScroll = 0; break;
        case 2: g_screen = SCR_ALLOW; g_listIdx = 0; break;
        case 3: g_screen = SCR_SETTINGS; g_setIdx = 0; break;
        case 4: g_screen = SCR_ABOUT; break;
        case 5: g_screen = SCR_HOME; break;
      }
      break;
    case SCR_DEVICES:
    case SCR_ALERTS: {
      int idxs[MAX_DEV];
      int n = collectDevs(idxs, MAX_DEV, g_screen == SCR_ALERTS);
      if (n > 0 && g_listIdx < n) {
        g_detailIdx = idxs[g_listIdx];
        g_screen = SCR_DETAIL;
      } else {
        g_screen = SCR_MENU;
      }
      break;
    }
    case SCR_ALLOW:
      if (g_allowUsed > 0 && g_listIdx < g_allowUsed) {
        removeAllow(g_listIdx);
        if (g_listIdx >= g_allowUsed) g_listIdx = g_allowUsed - 1;
        toast("Removed");
      } else {
        g_screen = SCR_MENU;
      }
      break;
    case SCR_SETTINGS:
      switch (g_setIdx) {
        case 0: g_wifiOn = !g_wifiOn; savePrefs(); toast(g_wifiOn ? "WiFi on" : "WiFi off"); break;
        case 1: g_bleOn = !g_bleOn; savePrefs(); toast(g_bleOn ? "BLE on" : "BLE off"); break;
        case 2: g_probesOn = !g_probesOn; savePrefs(); toast(g_probesOn ? "Probe on" : "Probe off"); break;
        case 3: g_scanPeriodSec = (g_scanPeriodSec == 5) ? 10 : (g_scanPeriodSec == 10) ? 15 : (g_scanPeriodSec == 15) ? 30 : (g_scanPeriodSec == 30) ? 60 : 5; savePrefs(); break;
        case 4: g_leftWinSec = (g_leftWinSec == 15) ? 30 : (g_leftWinSec == 30) ? 45 : (g_leftWinSec == 45) ? 60 : (g_leftWinSec == 60) ? 120 : 15; savePrefs(); break;
        case 5: g_sleepOnIdle = !g_sleepOnIdle; savePrefs(); toast(g_sleepOnIdle ? "Sleep on" : "Sleep off"); break;
        case 6: g_bright = (g_bright >= 100) ? 20 : g_bright + 20; if (g_bright > 100) g_bright = 20; M5.Display.setBrightness(g_bright); break;
        case 7: dumpSerial(); toast("Dumped serial"); break;
        case 8: g_screen = SCR_MENU; break;
      }
      break;
    case SCR_DETAIL:
    case SCR_ABOUT:
      g_screen = SCR_MENU;
      break;
    default:
      g_screen = SCR_HOME;
      break;
  }
  g_uiForce = true;
}
