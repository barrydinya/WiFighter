#pragma once
#include "wf_core.h"

static void toast(const char* msg) {
  strncpy(g_toast, msg, sizeof(g_toast) - 1);
  g_toastUntil = millis() + 1500;
}

static void drawSplash() {
  M5.Display.fillScreen(0x0000);
  M5.Display.setTextColor(0xFFFF);
  M5.Display.setCursor(20, 40);
  M5.Display.setTextSize(2);
  M5.Display.print("WiFighter");
  M5.Display.setTextSize(1);
  M5.Display.setCursor(20, 70);
  M5.Display.printf("v%s", FW_VERSION);
  M5.Display.setCursor(20, 90);
  M5.Display.print(boardLabel());
  delay(800);
  M5.Display.fillScreen(0x0000);
}

static void header(const char* title, uint16_t col = 0x07E0) {
  M5.Display.fillRect(0, 0, 240, 16, 0x1082);
  M5.Display.setTextColor(col);
  M5.Display.setCursor(4, 4);
  M5.Display.print(title);
  int bat = M5.Power.getBatteryLevel();
  M5.Display.setCursor(180, 4);
  M5.Display.printf("%d%%", bat);
}

static void drawCountTile(int x, int y, const char* label, int val, uint16_t col) {
  M5.Display.fillRect(x, y, 54, 28, 0x1082);
  M5.Display.drawRect(x, y, 54, 28, col);
  M5.Display.setTextColor(col);
  M5.Display.setCursor(x + 4, y + 2);
  M5.Display.print(label);
  M5.Display.setTextColor(0xFFFF);
  M5.Display.setCursor(x + 16, y + 14);
  M5.Display.printf("%2d", val);
}

// Simple sweep indicator: arc-like using filled sectors approximation via bars or circle
static void drawSweepRing(int cx, int cy, int r, uint16_t col) {
  // Draw a progress ring using multiple lines or filled arc approximation
  float progress = 0.0f;
  switch (g_phase) {
    case PH_WIFI_START: case PH_WIFI_POLL: progress = 0.33f; break;
    case PH_PROBE_ARM: case PH_PROBE_CH: case PH_PROBE_DONE: progress = 0.66f; break;
    case PH_BLE: progress = 1.0f; break;
    case PH_FINISH: progress = 1.0f; break;
    default: progress = 0.0f;
  }
  // Simple: draw a circle outline and fill a sector with lines
  M5.Display.drawCircle(cx, cy, r, 0x7BEF);
  int steps = 12;
  int fillSteps = (int)(progress * steps);
  for (int i = 0; i < fillSteps; i++) {
    float ang = (i * 30.0f - 90.0f) * 3.14159f / 180.0f;
    int x2 = cx + (int)(r * cos(ang));
    int y2 = cy + (int)(r * sin(ang));
    M5.Display.drawLine(cx, cy, x2, y2, col);
  }
}

static void drawHome(bool full) {
  if (full) M5.Display.fillScreen(0x0000);
  header("HOME", phaseColor());

  int live = 0, left = 0, high = 0, tot = 0;
  for (int i = 0; i < MAX_DEV; i++) {
    if (!g_devs[i].used) continue;
    tot++;
    if (g_devs[i].left) left++; else live++;
    if (g_devs[i].tag == TAG_HIGH) high++;
  }

  drawCountTile(4, 20, "LIVE", live, 0x07E0);
  drawCountTile(62, 20, "LEFT", left, 0xF800);
  drawCountTile(120, 20, "HIGH", high, 0xFD20);
  drawCountTile(178, 20, "TOT", tot, 0x07FF);

  // Sweep ring on the right of progress
  drawSweepRing(210, 70, 12, phaseColor());

  int barW = map((int)g_phase, (int)PH_WAIT, (int)PH_FINISH, 0, 180);
  M5.Display.fillRect(10, 54, barW, 6, phaseColor());
  M5.Display.drawRect(10, 54, 180, 6, 0x7BEF);

  M5.Display.setTextColor(0xFFFF);
  M5.Display.setCursor(8, 64);
  M5.Display.printf("%s  %s", phaseLabel(), g_status);

  uint32_t nextMs = (g_lastScan + (uint32_t)g_scanPeriodSec * 1000UL);
  uint32_t rem = (nextMs > millis()) ? (nextMs - millis()) / 1000 : 0;
  M5.Display.setCursor(8, 76);
  M5.Display.printf("Next:%3lus  Scan:%s", rem, g_scanning ? "ON" : "OFF");

  M5.Display.setCursor(8, 90);
  if (g_lastLeft >= 0 && g_devs[g_lastLeft].used) {
    char mac[18];
    macFmt(g_devs[g_lastLeft].mac, mac, sizeof(mac));
    const char* kn = (g_devs[g_lastLeft].kind == KIND_WIFI) ? "W" : (g_devs[g_lastLeft].kind == KIND_PROBE) ? "P" : "B";
    const char* nm = g_devs[g_lastLeft].name[0] ? g_devs[g_lastLeft].name : (g_devs[g_lastLeft].ssid[0] ? g_devs[g_lastLeft].ssid : mac + 9);
    M5.Display.printf("Last:%s %s", kn, nm);
  } else {
    M5.Display.print("Last: none");
  }

  uint32_t up = (millis() - g_bootMs) / 1000;
  M5.Display.setCursor(8, 104);
  M5.Display.printf("W:%s B:%s P:%s  Up:%lum", g_wifiOn ? "ON" : "off", g_bleOn ? "ON" : "off", g_probesOn ? "ON" : "off", up / 60);

  if (g_bootErr[0] || g_radioErr[0]) {
    M5.Display.setTextColor(0xF800);
    M5.Display.setCursor(8, 118);
    M5.Display.print(g_bootErr[0] ? g_bootErr : g_radioErr);
  }

  if (millis() < g_toastUntil) {
    M5.Display.fillRect(40, 60, 160, 16, 0x0010);
    M5.Display.setTextColor(0xFFFF);
    M5.Display.setCursor(50, 64);
    M5.Display.print(g_toast);
  }
}

static void drawMenu(bool full) {
  if (full) M5.Display.fillScreen(0x0000);
  header("MENU", 0x07FF);
  const char* items[] = {"Scan", "Devices", "Alerts", "Allow List", "Settings", "Dump", "Clear", "About", "Home"};
  for (int i = 0; i < 9; i++) {
    int y = 20 + i * 12;
    if (i == g_menuIdx) M5.Display.fillRect(0, y - 2, 240, 12, 0x1082);
    M5.Display.setTextColor(i == g_menuIdx ? 0xFFFF : 0xC618);
    M5.Display.setCursor(8, y);
    M5.Display.print(items[i]);
    if (i == 1) {
      int n = 0;
      for (int d = 0; d < MAX_DEV; d++) if (g_devs[d].used) n++;
      M5.Display.printf(" (%d)", n);
    } else if (i == 2) {
      int n = 0;
      for (int d = 0; d < MAX_DEV; d++) if (g_devs[d].used && (g_devs[d].left || g_devs[d].tag == TAG_HIGH)) n++;
      M5.Display.printf(" (%d)", n);
    } else if (i == 3) {
      M5.Display.printf(" (%d)", g_allowCount);
    }
  }
  // Footer hint
  M5.Display.setTextColor(0x7BEF);
  M5.Display.setCursor(4, 122);
  M5.Display.print("A select  B next  hold B home");
}

// Collect indices prioritizing left devices
static int collectListIndices(int* out, int maxOut, bool alertsOnly) {
  int cnt = 0;
  // First left
  for (int i = 0; i < MAX_DEV && cnt < maxOut; i++) {
    if (!g_devs[i].used) continue;
    if (alertsOnly && !g_devs[i].left && g_devs[i].tag != TAG_HIGH) continue;
    if (g_devs[i].left) out[cnt++] = i;
  }
  // Then live
  for (int i = 0; i < MAX_DEV && cnt < maxOut; i++) {
    if (!g_devs[i].used) continue;
    if (alertsOnly && !g_devs[i].left && g_devs[i].tag != TAG_HIGH) continue;
    if (!g_devs[i].left) out[cnt++] = i;
  }
  return cnt;
}

static int listIndexToDev(int listIdx, bool alertsOnly) {
  int indices[MAX_DEV];
  int n = collectListIndices(indices, MAX_DEV, alertsOnly);
  if (listIdx < 0 || listIdx >= n) return -1;
  return indices[listIdx];
}

static void drawListScreen(const char* title, bool alertsOnly, bool full) {
  if (full) M5.Display.fillScreen(0x0000);
  header(title, 0xFD20);
  int indices[MAX_DEV];
  int total = collectListIndices(indices, MAX_DEV, alertsOnly);
  int start = (g_listIdx / 8) * 8; // simple paging
  int shown = 0;
  for (int k = start; k < total && shown < 8; k++) {
    int i = indices[k];
    int y = 20 + shown * 12;
    if (k == g_listIdx) M5.Display.fillRect(0, y - 2, 240, 12, 0x1082);
    M5.Display.setTextColor(g_devs[i].left ? 0xF800 : 0xFFFF);
    M5.Display.setCursor(4, y);
    char mac[18]; macFmt(g_devs[i].mac, mac, sizeof(mac));
    const char* kn = (g_devs[i].kind == KIND_WIFI) ? "W" : (g_devs[i].kind == KIND_PROBE) ? "P" : "B";
    const char* nm = g_devs[i].name[0] ? g_devs[i].name : (g_devs[i].ssid[0] ? g_devs[i].ssid : "");
    M5.Display.printf("%s %s %d %s", kn, mac + 9, g_devs[i].rssi, nm);
    shown++;
  }
  if (total == 0) {
    M5.Display.setCursor(8, 40);
    M5.Display.print("No devices");
  }
  M5.Display.setTextColor(0x7BEF);
  M5.Display.setCursor(4, 122);
  M5.Display.print("A detail  B next");
}

static void drawDetail() {
  if (g_detailIdx < 0 || g_detailIdx >= MAX_DEV || !g_devs[g_detailIdx].used) {
    M5.Display.fillScreen(0x0000);
    header("DETAIL", 0x07FF);
    M5.Display.setCursor(8, 40);
    M5.Display.print("No device");
    return;
  }
  M5.Display.fillScreen(0x0000);
  header("DETAIL", 0x07FF);
  Dev &d = g_devs[g_detailIdx];
  char mac[18];
  macFmt(d.mac, mac, sizeof(mac));
  const char* kn = (d.kind == KIND_WIFI) ? "WiFi" : (d.kind == KIND_PROBE) ? "Probe" : "BLE";
  const char* oui = ouiLookup(d.mac);
  M5.Display.setTextColor(0xFFFF);
  M5.Display.setCursor(8, 22);
  M5.Display.printf("%s  %s", kn, d.left ? "LEFT" : "LIVE");
  M5.Display.setCursor(8, 36);
  M5.Display.print(mac);
  M5.Display.setCursor(8, 50);
  M5.Display.printf("RSSI:%d Hits:%u", d.rssi, d.hits);
  M5.Display.setCursor(8, 64);
  const char* nm = d.name[0] ? d.name : d.ssid;
  if (nm[0]) M5.Display.printf("Name:%s", nm);
  M5.Display.setCursor(8, 78);
  if (oui[0]) M5.Display.printf("Vendor:%s", oui);
  else M5.Display.printf("Tag:%s", d.tag == TAG_HIGH ? "HIGH" : "none");
  M5.Display.setCursor(8, 100);
  M5.Display.print("A: Allow  B: Back");
}

static void drawAbout() {
  M5.Display.fillScreen(0x0000);
  header("ABOUT", 0x07E0);
  M5.Display.setTextColor(0xFFFF);
  M5.Display.setCursor(8, 30);
  M5.Display.printf("WiFighter v%s", FW_VERSION);
  M5.Display.setCursor(8, 46);
  M5.Display.print("Passive leftover tracker");
  M5.Display.setCursor(8, 62);
  M5.Display.print(boardLabel());
  M5.Display.setCursor(8, 78);
  M5.Display.print("Authorized use only");
  M5.Display.setCursor(8, 100);
  M5.Display.print("A: back   B: back");
}

static void render(bool force) {
  bool full = force || g_painted != g_screen;
  if (g_screen == SCR_HOME) drawHome(full);
  else if (g_screen == SCR_MENU) drawMenu(full);
  else if (g_screen == SCR_DEVICES) drawListScreen("DEVICES", false, full);
  else if (g_screen == SCR_ALERTS) drawListScreen("ALERTS", true, full);
  else if (g_screen == SCR_ABOUT) drawAbout();
  else if (g_screen == SCR_DETAIL) drawDetail();
  else if (g_screen == SCR_SETTINGS) {
    if (full) M5.Display.fillScreen(0x0000);
    header("SETTINGS", 0x07FF);
    const char* sets[] = {"WiFi", "BLE", "Probes", "Period", "LeftWin", "Sleep", "Done"};
    for (int i = 0; i < 7; i++) {
      int y = 20 + i * 14;
      if (i == g_setIdx) M5.Display.fillRect(0, y - 2, 240, 14, 0x1082);
      M5.Display.setTextColor(i == g_setIdx ? 0xFFFF : 0xC618);
      M5.Display.setCursor(8, y);
      M5.Display.print(sets[i]);
      M5.Display.setCursor(100, y);
      if (i == 0) M5.Display.print(g_wifiOn ? "ON" : "OFF");
      else if (i == 1) M5.Display.print(g_bleOn ? "ON" : "OFF");
      else if (i == 2) M5.Display.print(g_probesOn ? "ON" : "OFF");
      else if (i == 3) M5.Display.printf("%us", g_scanPeriodSec);
      else if (i == 4) M5.Display.printf("%us", g_leftWinSec);
      else if (i == 5) M5.Display.print(g_sleepOnIdle ? "ON" : "OFF");
    }
    M5.Display.setTextColor(0x7BEF);
    M5.Display.setCursor(4, 122);
    M5.Display.print("A change  B next");
  }
  else if (g_screen == SCR_ALLOW) {
    if (full) M5.Display.fillScreen(0x0000);
    header("ALLOW", 0x07E0);
    for (int i = 0; i < g_allowCount && i < 6; i++) {
      int y = 20 + i * 14;
      if (i == g_listIdx) M5.Display.fillRect(0, y - 2, 240, 14, 0x1082);
      M5.Display.setCursor(8, y);
      char mac[18]; macFmt(g_allow[i], mac, sizeof(mac));
      M5.Display.print(mac);
    }
    if (g_allowCount == 0) {
      M5.Display.setCursor(8, 40);
      M5.Display.print("Empty");
    }
    M5.Display.setCursor(8, 110);
    M5.Display.print("A: Remove  B: Back");
  }
  else if (g_screen == SCR_CONFIRM) {
    if (full) M5.Display.fillScreen(0x0000);
    header("CONFIRM", 0xF800);
    M5.Display.setCursor(8, 40);
    M5.Display.print("Clear all devices?");
    M5.Display.setCursor(8, 70);
    M5.Display.print("A: Yes   B: No");
  }
  else {
    if (full) M5.Display.fillScreen(0x0000);
    header("DETAIL", 0x07FF);
    M5.Display.setCursor(8, 30);
    M5.Display.print("Select device first");
  }
  g_painted = g_screen;
}

static void handleA() {
  if (g_screen == SCR_HOME) {
    g_scanning = !g_scanning;
    toast(g_scanning ? "scan on" : "scan off");
  } else if (g_screen == SCR_MENU) {
    if (g_menuIdx == 0) { g_scanning = !g_scanning; toast(g_scanning ? "scan on" : "scan off"); }
    else if (g_menuIdx == 1) { g_screen = SCR_DEVICES; g_listIdx = 0; }
    else if (g_menuIdx == 2) { g_screen = SCR_ALERTS; g_listIdx = 0; }
    else if (g_menuIdx == 3) { g_screen = SCR_ALLOW; g_listIdx = 0; }
    else if (g_menuIdx == 4) { g_screen = SCR_SETTINGS; g_setIdx = 0; }
    else if (g_menuIdx == 5) { dumpSerial(); toast("dumped"); }
    else if (g_menuIdx == 6) g_screen = SCR_CONFIRM;
    else if (g_menuIdx == 7) g_screen = SCR_ABOUT;
    else if (g_menuIdx == 8) g_screen = SCR_HOME;
    g_uiForce = true;
  } else if (g_screen == SCR_SETTINGS) {
    if (g_setIdx == 0) { g_wifiOn = !g_wifiOn; savePrefs(); toast(g_wifiOn ? "wifi on" : "wifi off"); }
    else if (g_setIdx == 1) { g_bleOn = !g_bleOn; savePrefs(); toast(g_bleOn ? "ble on" : "ble off"); }
    else if (g_setIdx == 2) { g_probesOn = !g_probesOn; savePrefs(); toast(g_probesOn ? "probe on" : "probe off"); }
    else if (g_setIdx == 3) { g_scanPeriodSec = (g_scanPeriodSec == 5) ? 10 : (g_scanPeriodSec == 10) ? 15 : (g_scanPeriodSec == 15) ? 30 : 5; savePrefs(); }
    else if (g_setIdx == 4) { g_leftWinSec = (g_leftWinSec == 15) ? 30 : (g_leftWinSec == 30) ? 45 : (g_leftWinSec == 45) ? 60 : 15; savePrefs(); }
    else if (g_setIdx == 5) { g_sleepOnIdle = !g_sleepOnIdle; savePrefs(); toast(g_sleepOnIdle ? "sleep on" : "sleep off"); }
    else if (g_setIdx == 6) g_screen = SCR_MENU;
    g_uiForce = true;
  } else if (g_screen == SCR_DEVICES || g_screen == SCR_ALERTS) {
    int dev = listIndexToDev(g_listIdx, g_screen == SCR_ALERTS);
    if (dev >= 0) {
      g_detailIdx = dev;
      g_screen = SCR_DETAIL;
    }
  } else if (g_screen == SCR_DETAIL) {
    if (g_detailIdx >= 0 && g_devs[g_detailIdx].used) {
      addAllow(g_devs[g_detailIdx].mac);
      toast("added to allow");
    }
  } else if (g_screen == SCR_ALLOW) {
    if (g_listIdx < g_allowCount) {
      removeAllow(g_listIdx);
      toast("removed");
      if (g_listIdx >= g_allowCount) g_listIdx = 0;
    }
  } else if (g_screen == SCR_CONFIRM) {
    clearTable();
    toast("cleared");
    g_screen = SCR_HOME;
  } else if (g_screen == SCR_ABOUT) {
    g_screen = SCR_MENU;
  }
  g_uiForce = true;
}

static void handleB() {
  if (g_screen == SCR_HOME) {
    g_lastScan = millis() - (uint32_t)g_scanPeriodSec * 1000UL;
    toast("scan now");
  } else if (g_screen == SCR_MENU) {
    g_menuIdx = (g_menuIdx + 1) % 9;
  } else if (g_screen == SCR_SETTINGS) {
    g_setIdx = (g_setIdx + 1) % 7;
  } else if (g_screen == SCR_DEVICES || g_screen == SCR_ALERTS) {
    int indices[MAX_DEV];
    int n = collectListIndices(indices, MAX_DEV, g_screen == SCR_ALERTS);
    if (n > 0) g_listIdx = (g_listIdx + 1) % n;
  } else if (g_screen == SCR_ALLOW) {
    g_listIdx = (g_listIdx + 1) % (g_allowCount > 0 ? g_allowCount : 1);
  } else if (g_screen == SCR_CONFIRM) {
    g_screen = SCR_MENU;
  } else {
    g_screen = SCR_MENU;
  }
  g_uiForce = true;
}
