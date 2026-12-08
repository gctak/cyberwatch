// CyberWatch - Copyright (C) 2026 Giovanna Cardoso Takingami
// Licensed under the GNU GPL v3.0. See the LICENSE file for details.

const int SERVER_PAGE_TOP = 158;

#if SERVER_MONITOR_ENABLED
const char *check_server() {
  bool connection = connect_any();
  const char *status = "";
  if (connection) {
    WiFiClientSecure client;
    client.setInsecure();  // não confere o certificado do site
    HTTPClient http;
    http.begin(client, SERVER_URL);  // prepara a consulta
    http.setTimeout(5000);           // espera no máximo 5 s pela resposta
    int code = http.GET();           // faz a consulta e devolve o código (ou negativo se falhar)
    http.end();
    if (code == 200) {
      status = "ONLINE";
    } else if ((code == 530) || (code == 502) || (code == 503) || (code == 504)) {
      status = "OFFLINE";
    } else {
      status = "UNKNOWN";
    }
  } else {
    status = "NO NETWORK";
  }

  disconnect_wifi();

  return status;
}

void draw_server_unit(int y, uint16_t ledColor) {
  int x = ((LCD_WIDTH - 160) / 2) & ~1;
  gfx->fillRect(x, y, 160, 52, colorWhite);
  gfx->fillRect(x + 4, y + 4, 152, 44, BLACK);
  fill_even_circle(x + 24, y + 26, 6, ledColor);
  gfx->fillRect(x + 44, y + 24, 96, 4, colorWhite);
}

void show_server_page() {
  currentPage = SERVER_PAGE_ID;
  gfx->fillRect(0, 60, LCD_WIDTH, LCD_HEIGHT - 60, BLACK);  //limpa
  draw_arrow_right(374, 282, colorGrey);
  uint16_t ledColor = colorGrey;
  draw_server_unit(SERVER_PAGE_TOP, ledColor);
  draw_server_unit(SERVER_PAGE_TOP + 68, ledColor);
  gfx->setTextColor(colorWhite, BLACK);
  gfx->setTextSize(5);
  int nameWidth = strlen(SERVER_NAME) * 30;
  int nameX = ((LCD_WIDTH - nameWidth) / 2) & ~1;
  gfx->setCursor(nameX, SERVER_PAGE_TOP + 146);
  gfx->print(SERVER_NAME);
  gfx->setTextColor(colorGrey, BLACK);
  gfx->setTextSize(2);
  gfx->setCursor(90, SERVER_PAGE_TOP + 206);
  gfx->print("STATUS: CHECKING...");
  serverCheckPending = true;
}

void show_server_result() {
  draw_server_unit(SERVER_PAGE_TOP, lastServerLedColor);
  draw_server_unit(SERVER_PAGE_TOP + 68, lastServerLedColor);
  int width = (8 + strlen(lastServerStatus)) * 12;           // 8 do "STATUS: " + o resultado
  int x = ((LCD_WIDTH - width) / 2) & ~1;                    // centraliza e deixa par
  gfx->fillRect(90, SERVER_PAGE_TOP + 206, 228, 16, BLACK);  // apaga a linha inteira
  gfx->setCursor(x, SERVER_PAGE_TOP + 206);
  gfx->printf("STATUS: %s", lastServerStatus);
  lastScreenRefresh = millis();
}

void check_server_task(void *parameter) {
  while (true) {
    if (!serverCheckPending) {  // se ninguém pediu
      delay(100);
      continue;  // pula o resto e vai pra próxima volta
    }
    serverCheckPending = false;
    uint16_t ledColor = colorGrey;
    if ((iphoneConnHandle == BLE_HS_CONN_HANDLE_NONE) && (settings[SETTING_BLUETOOTH_INDEX].value == 1)) {
      NimBLEDevice::stopAdvertising();
    }
    const char *status = check_server();
    if ((iphoneConnHandle == BLE_HS_CONN_HANDLE_NONE) && (settings[SETTING_BLUETOOTH_INDEX].value == 1)) {
      bool advertisingRestarted = NimBLEDevice::startAdvertising();
      if (!advertisingRestarted) {
        USBSerial.printf("(%lu) [BLE] Failed to restart advertising.\n", millis());
      }
    }
    if (strcmp(status, "ONLINE") == 0) {  // as letras são iguais?
      ledColor = colorGreen;
    } else if (strcmp(status, "OFFLINE") == 0) {
      ledColor = colorRed;
    } else if (strcmp(status, "UNKNOWN") == 0) {
      ledColor = colorYellow;
    }
    lastServerLedColor = ledColor;
    lastServerStatus = status;
    serverResultPending = true;
  }
}
#endif