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

  // Colored count tiles
  drawCountTile(4, 20, "LIVE", live, 0x07E0);
  drawCountTile(62, 20, "LEFT", left, 0xF800);
  drawCountTile(120, 20, "HIGH", high, 0xFD20);
  drawCountTile(178, 20, "TOT", tot, 0x07FF);

  // Phase-colored progress bar
  int barW = map((int)g_phase, (int)PH_WAIT, (int)PH_FINISH, 0, 220);
  M5.Display.fillRect(10, 54, barW, 6, phaseColor());
  M5.Display.drawRect(10, 54, 220, 6, 0x7BEF);

  M5.Display.setTextColor(0xFFFF);
  M5.Display.setCursor(8, 64);
  M5.Display.printf("%s  %s", phaseLabel(), g_status);

  uint32_t nextMs = (g_lastScan + (uint32_t)g_scanPeriodSec * 1000UL);
  uint32_t rem = (nextMs > millis()) ? (nextMs - millis()) / 1000 : 0;
  M5.Display.setCursor(8, 76);
  M5.Display.printf("Next:%3lus  Scan:%s", rem, g_scanning ? "ON" : "OFF");

  // Last left card
  M5.Display.setCursor(8, 90);
  if (g_lastLeft >= 0 && g_devs[g_lastLeft].used) {
    char mac[18];
    macFmt(g_devs[g_lastLeft].mac, mac, sizeof(mac));
    const char* kn = (g_devs[g_lastLeft].kind == KIND_WIFI) ? "W" : (g_devs[g_lastLeft].kind == KIND_PROBE) ? "P" : "B";
    M5.Display.printf("Last:%s %s", kn, mac);
  } else {
    M5.Display.print("Last: none");
  }

  // Radios + uptime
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
    }
  }
}

static void drawListScreen(const char* title, bool alertsOnly, bool full) {
  if (full) M5.Display.fillScreen(0x0000);
  header(title, 0xFD20);
  int shown = 0;
  for (int i = 0; i < MAX_DEV && shown < 8; i++) {
    if (!g_devs[i].used) continue;
    if (alertsOnly && !g_devs[i].left && g_devs[i].tag != TAG_HIGH) continue;
    int y = 20 + shown * 12;
    if (shown == g_listIdx) M5.Display.fillRect(0, y - 2, 240, 12, 0x1082);
    M5.Display.setTextColor(g_devs[i].left ? 0xF800 : 0xFFFF);
    M5.Display.setCursor(4, y);
    char mac[18]; macFmt(g_devs[i].mac, mac, sizeof(mac));
    const char* kn = (g_devs[i].kind == KIND_WIFI) ? "W" : (g_devs[i].kind == KIND_PROBE) ? "P" : "B";
    M5.Display.printf("%s %s %d", kn, mac + 9, g_devs[i].rssi); // short MAC
    shown++;
  }
  if (shown == 0) {
    M5.Display.setCursor(8, 40);
    M5.Display.print("No devices");
  }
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
  }
  else if (g_screen == SCR_ALLOW) {
    if (full) M5.Display.fillScreen(0x0000);
    header("ALLOW", 0x07E0);
    for (int i = 0; i < g_allowCount && i < 6; i++) {
      int y = 20 + i * 14;
      M5.Display.setCursor(8, y);
      char mac[18]; macFmt(g_allow[i], mac, sizeof(mac));
      M5.Display.print(mac);
    }
    if (g_allowCount == 0) {
      M5.Display.setCursor(8, 40);
      M5.Display.print("Empty");
    }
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
    else if (g_menuIdx == 1) g_screen = SCR_DEVICES;
    else if (g_menuIdx == 2) g_screen = SCR_ALERTS;
    else if (g_menuIdx == 3) g_screen = SCR_ALLOW;
    else if (g_menuIdx == 4) g_screen = SCR_SETTINGS;
    else if (g_menuIdx == 5) { dumpSerial(); toast("dumped"); }
    else if (g_menuIdx == 6) { clearTable(); toast("cleared"); g_screen = SCR_HOME; }
    else if (g_menuIdx == 7) g_screen = SCR_ABOUT;
    else if (g_menuIdx == 8) g_screen = SCR_HOME;
    g_uiForce = true;
  } else if (g_screen == SCR_SETTINGS) {
    if (g_setIdx == 0) { g_wifiOn = !g_wifiOn; savePrefs(); toast(g_wifiOn ? "wifi on" : "wifi off"); }
    else if (g_setIdx == 1) { g_bleOn = !g_bleOn; savePrefs(); toast(g_bleOn ? "ble on" : "ble off"); }
    else if (g_setIdx == 2) { g_probesOn = !g_probesOn; savePrefs(); toast(g_probesOn ? "probe on" : "probe off"); }
    else if (g_setIdx == 6) g_screen = SCR_MENU;
    g_uiForce = true;
  } else if (g_screen == SCR_ABOUT || g_screen == SCR_DEVICES || g_screen == SCR_ALERTS || g_screen == SCR_ALLOW) {
    g_screen = SCR_MENU;
  }
}

static void handleB() {
  if (g_screen == SCR_HOME) {
    // force next cycle
    g_lastScan = millis() - (uint32_t)g_scanPeriodSec * 1000UL;
    toast("scan now");
  } else if (g_screen == SCR_MENU) {
    g_menuIdx = (g_menuIdx + 1) % 9;
  } else if (g_screen == SCR_SETTINGS) {
    g_setIdx = (g_setIdx + 1) % 7;
  } else if (g_screen == SCR_DEVICES || g_screen == SCR_ALERTS) {
    g_listIdx = (g_listIdx + 1) % 8;
  } else {
    g_screen = SCR_MENU;
  }
  g_uiForce = true;
}
