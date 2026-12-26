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

static void drawHome(bool full) {
  if (full) M5.Display.fillScreen(0x0000);
  header("HOME", phaseColor());

  // Counts
  int live = 0, left = 0, high = 0, tot = 0;
  for (int i = 0; i < MAX_DEV; i++) {
    if (!g_devs[i].used) continue;
    tot++;
    if (g_devs[i].left) left++; else live++;
    if (g_devs[i].tag == TAG_HIGH) high++;
  }

  M5.Display.setTextColor(0xFFFF);
  M5.Display.setCursor(8, 22);
  M5.Display.printf("LIVE:%2d  LEFT:%2d  HIGH:%2d  TOT:%2d", live, left, high, tot);

  // Phase bar
  int barW = map(g_phase, PH_WAIT, PH_FINISH, 0, 220);
  M5.Display.fillRect(10, 40, barW, 6, phaseColor());
  M5.Display.drawRect(10, 40, 220, 6, 0x7BEF);

  M5.Display.setCursor(8, 52);
  M5.Display.printf("Phase: %s  %s", phaseLabel(), g_status);

  uint32_t next = (g_lastScan + (uint32_t)g_scanPeriodSec * 1000) - millis();
  if (next > 60000) next = 0;
  M5.Display.setCursor(8, 66);
  M5.Display.printf("Next: %lus  Scan:%s", next / 1000, g_scanning ? "ON" : "OFF");

  // Last left
  M5.Display.setCursor(8, 82);
  if (g_lastLeft >= 0 && g_devs[g_lastLeft].used) {
    char mac[18];
    macFmt(g_devs[g_lastLeft].mac, mac, sizeof(mac));
    M5.Display.printf("Last LEFT: %s", mac);
  } else {
    M5.Display.print("Last LEFT: none");
  }

  // Radios
  M5.Display.setCursor(8, 100);
  M5.Display.printf("W:%s B:%s P:%s", g_wifiOn ? "ON" : "off", g_bleOn ? "ON" : "off", g_probesOn ? "ON" : "off");

  if (g_bootErr[0] || g_radioErr[0]) {
    M5.Display.setTextColor(0xF800);
    M5.Display.setCursor(8, 114);
    M5.Display.print(g_bootErr[0] ? g_bootErr : g_radioErr);
  }

  if (millis() < g_toastUntil) {
    M5.Display.fillRect(40, 50, 160, 20, 0x0010);
    M5.Display.setTextColor(0xFFFF);
    M5.Display.setCursor(50, 56);
    M5.Display.print(g_toast);
  }
}

static void drawMenu(bool full) {
  if (full) M5.Display.fillScreen(0x0000);
  header("MENU", 0x07FF);
  const char* items[] = {"Scan toggle", "Devices", "Alerts", "Allow List", "Settings", "Dump Serial", "Clear Table", "About", "Home"};
  for (int i = 0; i < 9; i++) {
    int y = 20 + i * 12;
    if (i == g_menuIdx) M5.Display.fillRect(0, y - 2, 240, 12, 0x1082);
    M5.Display.setTextColor(i == g_menuIdx ? 0xFFFF : 0xC618);
    M5.Display.setCursor(8, y);
    M5.Display.print(items[i]);
    if (i == 1) { int n = 0; for (int d = 0; d < MAX_DEV; d++) if (g_devs[d].used) n++; M5.Display.printf(" (%d)", n); }
  }
}

static void drawListScreen(const char* title, bool alertsOnly, bool full) {
  if (full) M5.Display.fillScreen(0x0000);
  header(title, 0xFD20);
  // Simple list of first few
  int shown = 0;
  for (int i = 0; i < MAX_DEV && shown < 8; i++) {
    if (!g_devs[i].used) continue;
    if (alertsOnly && !g_devs[i].left && g_devs[i].tag != TAG_HIGH) continue;
    int y = 20 + shown * 12;
    if (shown == g_listIdx) M5.Display.fillRect(0, y - 2, 240, 12, 0x1082);
    M5.Display.setTextColor(0xFFFF);
    M5.Display.setCursor(4, y);
    char mac[18]; macFmt(g_devs[i].mac, mac, sizeof(mac));
    M5.Display.printf("%c %s %d", g_devs[i].left ? 'L' : ' ', mac, g_devs[i].rssi);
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
  M5.Display.print("A: back");
}

static void render(bool force) {
  bool full = force || g_painted != g_screen;
  if (g_screen == SCR_HOME) drawHome(full);
  else if (g_screen == SCR_MENU) drawMenu(full);
  else if (g_screen == SCR_DEVICES) drawListScreen("DEVICES", false, full);
  else if (g_screen == SCR_ALERTS) drawListScreen("ALERTS", true, full);
  else if (g_screen == SCR_ABOUT) drawAbout();
  else if (g_screen == SCR_CONFIRM) {
    M5.Display.fillScreen(0x0000);
    header("CONFIRM", 0xF800);
    M5.Display.setCursor(20, 50);
    M5.Display.print("Clear device table?");
    M5.Display.setCursor(20, 80);
    M5.Display.print("A=Yes  B=No");
  } else {
    M5.Display.fillScreen(0x0000);
    header("SCREEN", 0xFFFF);
    M5.Display.setCursor(8, 40);
    M5.Display.print("Coming soon");
  }
  g_painted = g_screen;
}

static void handleA() {
  if (g_screen == SCR_HOME) {
    g_scanning = !g_scanning;
    toast(g_scanning ? "scan on" : "scan off");
  } else if (g_screen == SCR_MENU) {
    switch (g_menuIdx) {
      case 0: g_scanning = !g_scanning; toast(g_scanning ? "scan on" : "scan off"); break;
      case 1: g_screen = SCR_DEVICES; g_listIdx = 0; break;
      case 2: g_screen = SCR_ALERTS; g_listIdx = 0; break;
      case 3: g_screen = SCR_ALLOW; break;
      case 4: g_screen = SCR_SETTINGS; break;
      case 5: dumpSerial(); toast("dumped"); break;
      case 6: g_screen = SCR_CONFIRM; break;
      case 7: g_screen = SCR_ABOUT; break;
      case 8: g_screen = SCR_HOME; break;
    }
  } else if (g_screen == SCR_CONFIRM) {
    clearTable();
    toast("cleared");
    g_screen = SCR_MENU;
  } else if (g_screen == SCR_ABOUT || g_screen == SCR_DEVICES || g_screen == SCR_ALERTS) {
    g_screen = SCR_MENU;
  }
  g_uiForce = true;
}

static void handleB() {
  if (g_screen == SCR_HOME) {
    g_screen = SCR_MENU;
    g_menuIdx = 0;
  } else if (g_screen == SCR_MENU) {
    g_menuIdx = (g_menuIdx + 1) % 9;
  } else if (g_screen == SCR_DEVICES || g_screen == SCR_ALERTS) {
    g_listIdx++;
  } else if (g_screen == SCR_CONFIRM) {
    g_screen = SCR_MENU;
  } else {
    g_screen = SCR_HOME;
  }
  g_uiForce = true;
}
