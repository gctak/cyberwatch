// CyberWatch - Copyright (C) 2026 Giovanna Cardoso Takingami
// Licensed under the GNU GPL v3.0. See the LICENSE file for details.

bool connect_wifi(const char *ssid, const char *password) {
  int attempts = 0;
  WiFi.disconnect(true);  // 1º: desiste da tentativa anterior
  delay(100);
  WiFi.begin(ssid, password);  // 2º: começa a nova, do zero
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    attempts += 1;
  }
  return WiFi.status() == WL_CONNECTED;
}

bool connect_any() {
  WiFi.setAutoReconnect(false);  // "não insista sozinho"
  bool connected = connect_wifi(HOME_SSID, HOME_PASSWORD) || connect_wifi(HOTSPOT_SSID, HOTSPOT_PASSWORD);
  if (!connected) {
    USBSerial.printf("(%lu) [WIFI] Failed to connect to Wi-Fi | Status: %d\n", millis(), WiFi.status());
  } else {
    USBSerial.printf("(%lu) [WIFI] Connected successfully | SSID: %s\n", millis(), WiFi.SSID().c_str());
  }

  wifiIconPending = true;

  return connected;
}

void disconnect_wifi() {
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  wifiIconPending = true;
}

void update_wifi_icon() {
  gfx->fillRect(84, 38, 30, 22, BLACK);  // apaga a área do Wi-Fi
  if (WiFi.status() != WL_CONNECTED) {   // se o wifi não estiver sendo executado
    return;
  }
  draw_wifi_icon(98, 58, colorGrey);
}

void sync_time() {
  struct timeval zero = { 0, 0 };         // "1º de janeiro de 1970, 0h"
  settimeofday(&zero, NULL);              // zera o relógio interno
  configTime(-10800, 0, "pool.ntp.org");  // configura de onde pegar a hora e o fuso
  struct tm timeinfo;                     // cria uma "caixa" pra guardar a hora
  int ntp_attempts = 0;
  while (getLocalTime(&timeinfo, 1000) != true && ntp_attempts < 10) {
    show_time();
    delay(500);
    ntp_attempts += 1;
  }
  if (ntp_attempts < 10) {
    rtc.setDateTime(timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday, timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
    USBSerial.printf("(%lu) [NTP] Time synchronized successfully.\n", millis());
  } else {
    USBSerial.printf("(%lu) [NTP] Failed to synchronize time with NTP server.\n", millis());
  }
}