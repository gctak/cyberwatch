// CyberWatch - Copyright (C) 2026 Giovanna Cardoso Takingami
// Licensed under the GNU GPL v3.0. See the LICENSE file for details.

void show_date() {
  const int size = 3;                      // tamanho da fonte da data
  const int chars = 9;                     // "SEX 27/11" tem 9 caracteres
  int width = (chars * 6 - 1) * size;      // largura visível
  int x = ((LCD_WIDTH - width) / 2) & ~1;  // centralizado, par
  int y = 134;                             // y da data = começo das horas − altura da data − espaço
  RTC_DateTime datetime = rtc.getDateTime();
  gfx->setTextColor(colorRed, BLACK);
  gfx->setTextSize(size);
  gfx->setCursor(x, y);
  gfx->printf("%s %02d/%02d", WEEKDAYS[datetime.getWeek()], datetime.getDay(), datetime.getMonth());
}

void show_time() {
  const int size = 14;
  int width = 11 * size;                    // 5 + 1 + 5 pontos, cada um com "size" pixels
  int lineHeight = 7 * size;                // 7 pontos de altura
  int hoursY = 180;                         // onde as horas começam
  int x = ((LCD_WIDTH - width) / 2) & ~1;   // metade do que sobra, arredondado pra par
  int minutesY = hoursY + lineHeight + 20;  // começo das horas + altura delas + espaço
  RTC_DateTime datetime = rtc.getDateTime();
  gfx->setTextColor(colorWhite, BLACK);
  gfx->setTextSize(size);
  gfx->setCursor(x, hoursY);
  gfx->printf("%02d", datetime.getHour());
  gfx->setCursor(x, minutesY);
  gfx->printf("%02d", datetime.getMinute());
}

void show_status_bar() {
  update_bluetooth_icon();
  update_wifi_icon();
}

void show_battery(int percent, bool chargingState) {
  int fillWidth = (32 * percent / 100) & ~1;
  gfx->fillRect(314, 40, 32, 16, gfx->color565(0x2C, 0x2C, 0x2E));
  gfx->fillRect(346, 44, 4, 8, gfx->color565(0x2C, 0x2C, 0x2E));
  if (chargingState) {
    gfx->fillRect(314, 40, fillWidth, 16, colorGreen);
    for (int line = 0; line < 8; line++) {
      gfx->fillRect(324 + BOLT_START[line] * 2, 40 + line * 2, BOLT_LEN[line] * 2, 2, colorWhite);
    }
  } else if (percent <= 20) {
    gfx->fillRect(314, 40, fillWidth, 16, colorYellow);
  } else {
    gfx->fillRect(314, 40, fillWidth, 16, gfx->color565(0x8E, 0x8E, 0x93));
  }
}

void show_navigation_arrows() {
  draw_arrow_up(198, 70, colorGrey);
  update_notification_bell();
  draw_arrow_down(198, 466, colorGrey);
  draw_gear_icon(196, 440, colorGrey);
#if SERVER_MONITOR_ENABLED
  draw_arrow_left(30, 282, colorGrey);
  draw_mini_server(22, 304, colorGrey, lastServerLedColor);
#endif
  draw_arrow_right(374, 282, colorGrey);
  draw_music_icon(366, 304, colorGrey);
}

void show_clock_page() {
  if (currentPage == NOTIFICATION_PAGE_ID) {
    mark_visible_notifications_read();
    notificationPageIndex = 0;
    furthestPageIndex = 0;
  }
  currentPage = CLOCK_PAGE_ID;
  gfx->fillRect(0, 60, LCD_WIDTH, LCD_HEIGHT - 60, BLACK);
  show_date();
  show_time();
  show_navigation_arrows();
}

void show_media_page() {
  currentPage = MEDIA_PAGE_ID;
  gfx->fillRect(0, 60, LCD_WIDTH, LCD_HEIGHT - 60, BLACK);
  draw_arrow_left(30, 282, colorGrey);
  show_media_info();
}

void show_media_info() {
  if (trackTitle[0] == '\0') {
    draw_centered_text("Nada por aqui", 192, 4, colorGrey);
    draw_centered_text("", 244, 2, colorGrey);
    gfx->fillRect(0, MEDIA_BUTTONS_Y - MEDIA_PLAY_RADIUS, LCD_WIDTH, MEDIA_PLAY_RADIUS * 2, BLACK);
  } else {
    draw_centered_text(trackTitle, 192, 4, colorWhite);
    draw_centered_text(trackArtist, 244, 2, colorGrey);
    draw_play_pause_button(MEDIA_PLAY_X, MEDIA_BUTTONS_Y, MEDIA_PLAY_RADIUS, isPlaying);
    const int skipSize = 32;
    const int skipWidth = skipSize + ((skipSize / 8) & ~1);
    draw_previous_icon((MEDIA_PREVIOUS_X - skipWidth / 2) & ~1, (MEDIA_BUTTONS_Y - skipSize / 2) & ~1, skipSize, colorWhite);
    draw_next_icon((MEDIA_NEXT_X - skipWidth / 2) & ~1, (MEDIA_BUTTONS_Y - skipSize / 2) & ~1, skipSize, colorWhite);
  }
}

void handle_media_tap(int x, int y) {
  if (trackTitle[0] == '\0') {  // sem música, os botões não aparecem, então não respondem
    return;
  }
  if (is_touch_inside(x, y, MEDIA_PLAY_X, MEDIA_BUTTONS_Y, MEDIA_PLAY_RADIUS)) {
    send_ams_command(2);  // Toggle Play/Pause
  } else if (is_touch_inside(x, y, MEDIA_NEXT_X, MEDIA_BUTTONS_Y, MEDIA_SKIP_TOUCH_SIZE)) {
    send_ams_command(3);  // Next Track
  } else if (is_touch_inside(x, y, MEDIA_PREVIOUS_X, MEDIA_BUTTONS_Y, MEDIA_SKIP_TOUCH_SIZE)) {
    send_ams_command(4);  // Previous Track
  }
}

void show_notification_page() {
  currentPage = NOTIFICATION_PAGE_ID;
  gfx->fillRect(0, 60, LCD_WIDTH, LCD_HEIGHT - 60, BLACK);
  draw_centered_text("NOTIFICACOES", 84, 4, colorWhite);
  draw_arrow_down(198, 466, colorGrey);
  show_notification_list();
}

void draw_notification_item(int y, const char* app, const char* title, const char* message, const char* time, bool isNew) {
  const int textSize = 2;
  const int margin = 30;
  const int indicatorWidth = 4;
  const int lineHeight = 7 * textSize;
  const int lineGap = 10;
  const char* lineEnding = "";
  const int separatorGap = 24;
  int textX = margin + indicatorWidth + 12;
  int timeWidth = (6 * strlen(time) - 1) * textSize;
  int timeX = (LCD_WIDTH - margin - timeWidth) & ~1;  // começa de forma  a terminar na margem da direita
  int messageY = y + lineHeight + lineGap;
  int indicatorHeight = 2 * lineHeight + lineGap;
  int maxChars = ((LCD_WIDTH - margin - textX) / textSize + 1) / 6;
  char line[NOTIFICATION_TITLE_SIZE + NOTIFICATION_MESSAGE_SIZE + 1];  // "título: mensagem" (31 + 2 + 63 + '\0')
  if (title[0] == '\0') {
    snprintf(line, sizeof(line), "%s", message);
  } else {
    snprintf(line, sizeof(line), "%s: %s", title, message);
  }
  // apaga o item antigo antes de desenhar (senão sobra texto de uma notificação mais comprida)
  gfx->fillRect(margin, y, LCD_WIDTH - (2 * margin), indicatorHeight, BLACK);
  gfx->fillRect(margin, y, indicatorWidth, indicatorHeight, isNew ? colorRed : colorGrey);
  gfx->setTextSize(textSize);
  gfx->setTextColor(colorWhite, BLACK);
  gfx->setCursor(textX, y);
  gfx->print(app);
  gfx->setTextColor(colorGrey, BLACK);
  gfx->setCursor(timeX, y);
  gfx->print(time);
  gfx->setCursor(textX, messageY);
  int lineChars = strlen(line);
  if (lineChars > maxChars) {
    lineChars = maxChars - 3;
    lineEnding = "...";
  }
  gfx->printf("%.*s%s", lineChars, line, lineEnding);
  gfx->fillRect(margin, y + indicatorHeight + separatorGap, LCD_WIDTH - (2 * margin), 2, colorGrey);
}

void show_notification_list() {
  const int notificationListTop = 160;
  const int notificationItemHeight = 88;
  Notification visible[NOTIFICATIONS_PER_PAGE];
  xSemaphoreTake(notificationsMutex, portMAX_DELAY);
  int lastPageIndex = (notificationCount - 1) / NOTIFICATIONS_PER_PAGE;
  if (notificationPageIndex > lastPageIndex) {
    notificationPageIndex = lastPageIndex;  // a página sumiu: volta pra última que existe
  }
  if (notificationPageIndex > furthestPageIndex) {  // se a página de agora passou da mais longe, atualiza
    furthestPageIndex = notificationPageIndex;
  }
  int firstIndex = notificationPageIndex * NOTIFICATIONS_PER_PAGE;
  int remaining = notificationCount - firstIndex;
  int visibleCount = (remaining > NOTIFICATIONS_PER_PAGE) ? NOTIFICATIONS_PER_PAGE : remaining;  // se sobra mais do que cabem, mostra o limite; senão, mostra quantas sobram
  for (int i = 0; i < visibleCount; i++) {
    visible[i] = notifications[firstIndex + i];
  }
  xSemaphoreGive(notificationsMutex);
  for (int i = 0; i < visibleCount; i++) {
    draw_notification_item(notificationListTop + (notificationItemHeight * i), visible[i].app, visible[i].title, visible[i].message, visible[i].time, visible[i].isNew);
  }
  int emptyY = notificationListTop + (notificationItemHeight * visibleCount);
  int listEndY = notificationListTop + (notificationItemHeight * NOTIFICATIONS_PER_PAGE);
  int messageY = (((notificationListTop + listEndY) / 2) - 16) & ~1;
  gfx->fillRect(0, emptyY, LCD_WIDTH, listEndY - emptyY, BLACK);  // apaga a faixa inteira entre a última foto e o fim da lista
  if (visibleCount == 0) {
    draw_centered_text("SEM NOTIFICACOES", messageY, 4, colorGrey);
  }
  draw_page_indicator(lastPageIndex + 1, notificationPageIndex);
}

void mark_visible_notifications_read() {
  xSemaphoreTake(notificationsMutex, portMAX_DELAY);
  int seenCount = (furthestPageIndex + 1) * NOTIFICATIONS_PER_PAGE;  // quantas passaram pela tela
  int markCount = (notificationCount > seenCount) ? seenCount : notificationCount;
  for (int i = 0; i < markCount; i++) {
    notifications[i].isNew = false;
  }
  xSemaphoreGive(notificationsMutex);
}

void update_notification_bell() {
  xSemaphoreTake(notificationsMutex, portMAX_DELAY);
  int newCount = 0;
  for (int i = 0; i < notificationCount; i++) {
    if (notifications[i].isNew) {
      newCount++;
    }
  }
  xSemaphoreGive(notificationsMutex);
  draw_bell_icon(196, 86, (newCount > 0) ? colorRed : colorGrey);
  gfx->fillRect(224, 86, 10, 16, BLACK);
  if (newCount > 0) {
    gfx->setTextSize(2);
    gfx->setTextColor(colorRed, BLACK);
    gfx->setCursor(224, 86);
    gfx->print(newCount);
  }
}

void draw_page_indicator(int pageCount, int currentIndex) {
  const int squareSize = 10;
  const int squareGap = 8;
  const int squareY = 440;
  gfx->fillRect(0, squareY, LCD_WIDTH, squareSize, BLACK);
  if (pageCount <= 1) {
    return;
  }
  int rowWidth = (pageCount * squareSize) + ((pageCount - 1) * squareGap);
  int firstX = ((LCD_WIDTH - rowWidth) / 2) & ~1;
  for (int i = 0; i < pageCount; i++) {
    int squareX = firstX + i * (squareSize + squareGap);
    gfx->fillRect(squareX, squareY, squareSize, squareSize, (i == currentIndex) ? (colorWhite) : (colorGrey));
  }
}

void show_current_page() {
  if (currentPage == CLOCK_PAGE_ID) {
    show_clock_page();
  } else if (currentPage == MEDIA_PAGE_ID) {
    show_media_page();
  } else if (currentPage == NOTIFICATION_PAGE_ID) {
    show_notification_page();
  } else if (currentPage == SETTINGS_PAGE_ID) {
    show_settings_page();
  } else if (currentPage == PASSKEY_PAGE_ID) {
    show_passkey_page();
  } else if (currentPage == FORGET_PAGE_ID) {
    show_forget_page();
  } else if (currentPage == SLIDER_PAGE_ID) {
    show_slider_page(sliderIndex);
  }
#if SERVER_MONITOR_ENABLED
  else if (currentPage == SERVER_PAGE_ID) {
    show_server_page();
  }
#endif
}

void draw_setting_row(int i) {
  const char* text;
  char percentText[5];
  uint16_t textColor = colorWhite;
  if (settings[i].type == SETTING_TYPE_TOGGLE) {
    text = settings[i].value == 0 ? "OFF" : "ON";
    textColor = (settings[i].value == 0) ? colorRed : colorGreen;
  } else if (settings[i].type == SETTING_TYPE_ACTION) {
    text = "";
  } else {
    snprintf(percentText, sizeof(percentText), "%d%%", settings[i].value);
    text = percentText;
  }
  int textWidth = (6 * strlen(text) - 1) * SETTINGS_FONT_SIZE;
  int textX = SETTINGS_RIGHT_EDGE - textWidth;
  int y = SETTINGS_FIRST_Y + i * SETTINGS_ROW_HEIGHT;
  gfx->fillRect(SETTINGS_RIGHT_EDGE - SETTINGS_MAX_WIDTH, y, SETTINGS_MAX_WIDTH, 8 * SETTINGS_FONT_SIZE, BLACK);
  if (settings[i].type == SETTING_TYPE_ACTION) {
    draw_arrow_right(SETTINGS_RIGHT_EDGE - 8, y, colorWhite);
  }
  gfx->setTextSize(SETTINGS_FONT_SIZE);
  // desenha o valor da configuração
  gfx->setTextColor(textColor);
  gfx->setCursor(textX, y);
  gfx->print(text);
  // desenha o nome da configuração
  gfx->setTextColor(colorWhite);
  gfx->setCursor(SETTINGS_MARGIN, y);
  gfx->print(settings[i].label);
  int lastVisibleRow = (settings[SETTING_BLUETOOTH_INDEX].value == 0) ? (SETTING_FORGET_INDEX - 1) : (SETTINGS_COUNT - 1);
  if (i == lastVisibleRow) {
    return;
  }
  gfx->fillRect(SETTINGS_MARGIN, y + SETTINGS_TEXT_HEIGHT + SETTINGS_GAP, LCD_WIDTH - SETTINGS_MARGIN * 2, SETTINGS_SEPARATOR_HEIGHT, colorGrey);
}

void show_settings_page() {
  currentPage = SETTINGS_PAGE_ID;
  gfx->fillRect(0, 60, LCD_WIDTH, LCD_HEIGHT - 60, BLACK);
  draw_arrow_up(198, 70, colorGrey);
  draw_centered_text("AJUSTES", 116, 4, colorWhite);
  for (int i = 0; i < SETTINGS_COUNT; i++) {
    if ((settings[SETTING_BLUETOOTH_INDEX].value == 0) && (i == SETTING_FORGET_INDEX)) {

      continue;
    }
    draw_setting_row(i);
  }
}

void handle_settings_tap(int xTouch, int yTouch) {
  const int touchTop = SETTINGS_FIRST_Y - SETTINGS_GAP;
  if (yTouch < touchTop) {
    return;
  }
  int row = (yTouch - touchTop) / SETTINGS_ROW_HEIGHT;
  if (row > SETTINGS_COUNT - 1) {
    return;
  }
  if (settings[row].type == SETTING_TYPE_TOGGLE) {
    settings[row].value = !(settings[row].value);
    save_setting(row);
    if (row == SETTING_BLUETOOTH_INDEX) {
      if (settings[row].value == 0) {
        disable_ble();
      } else {
        enable_ble();
      }
      show_settings_page();
    } else {
      draw_setting_row(row);
    }
  } else if ((row == SETTING_FORGET_INDEX) && (settings[SETTING_BLUETOOTH_INDEX].value == 1)) {
    show_forget_page();
  } else if (settings[row].type == SETTING_TYPE_SLIDER) {
    show_slider_page(row);
  }
}

void save_setting(int index) {
  prefs.begin(SETTINGS_NAMESPACE, false);
  prefs.putInt(settings[index].label, settings[index].value);
  prefs.end();
}

void load_settings() {
  prefs.begin(SETTINGS_NAMESPACE, true);
  for (int i = 0; i < SETTINGS_COUNT; i++) {
    settings[i].value = prefs.getInt(settings[i].label, settings[i].value);
  }
  prefs.end();
}

void show_passkey_page() {
  currentPage = PASSKEY_PAGE_ID;
  gfx->fillRect(0, 60, LCD_WIDTH, LCD_HEIGHT - 60, BLACK);
  const char* title = "PAREAMENTO";
  const char* instruction = "Digite este codigo no seu iPhone";
  char code[7];
  snprintf(code, sizeof(code), "%06" PRIu32, passkey);
  draw_centered_text(title, 100, 4, colorWhite);
  draw_centered_text(instruction, 216, 2, colorGrey);
  draw_centered_text(code, 254, 8, colorWhite);
}

void show_forget_page() {
  currentPage = FORGET_PAGE_ID;
  gfx->fillRect(0, 60, LCD_WIDTH, LCD_HEIGHT - 60, BLACK);
  draw_centered_text("ESQUECER IPHONE", 116, 4, colorWhite);
  draw_centered_text("Remover o iPhone pareado?", 228, 2, colorGrey);
  draw_centered_text("Sera preciso parear de novo.", 252, 2, colorGrey);
  draw_button("CANCELAR", 30, 306, colorWhite);
  draw_button("ESQUECER", 220, 306, colorRed);
}

void handle_forget_tap(int x, int y) {
  if (is_touch_in_rect(x, y, FORGET_CANCEL_X, FORGET_BUTTONS_Y, FORGET_BUTTON_WIDTH, FORGET_BUTTON_HEIGHT)) {
    show_settings_page();
  } else if (is_touch_in_rect(x, y, FORGET_CONFIRM_X, FORGET_BUTTONS_Y, FORGET_BUTTON_WIDTH, FORGET_BUTTON_HEIGHT)) {
    if (iphoneConnHandle != BLE_HS_CONN_HANDLE_NONE) {  //só derruba a conexão se tiver uma
      pServer->disconnect(iphoneConnHandle);
    }
    NimBLEDevice::deleteAllBonds();
    USBSerial.printf("(%lu) [BLE] All bonds deleted\n", millis());
    show_settings_page();
  }
}

void apply_brightness() {
  int brightness = (255 * settings[SETTING_BRIGHTNESS_INDEX].value) / 100;
  gfx->setBrightness(brightness);
}

void show_slider_page(int index) {
  sliderIndex = index;
  currentPage = SLIDER_PAGE_ID;
  gfx->fillRect(0, 60, LCD_WIDTH, LCD_HEIGHT - 60, BLACK);
  draw_arrow_up(198, 70, colorGrey);
  draw_centered_text(settings[index].label, 116, 4, colorWhite);
  char minText[5];
  snprintf(minText, sizeof(minText), "%d%%", settings[index].minValue);
  gfx->setTextSize(2);
  gfx->setTextColor(colorGrey, BLACK);
  gfx->setCursor(SETTINGS_MARGIN, 330);
  gfx->print(minText);
  char maxText[5];
  snprintf(maxText, sizeof(maxText), "%d%%", settings[index].maxValue);
  int width = (6 * strlen(maxText) - 1) * 2;
  gfx->setCursor(SETTINGS_RIGHT_EDGE - width, 330);
  gfx->print(maxText);
  draw_slider_value();
}

void draw_slider_value() {
  int value = settings[sliderIndex].value;
  int minValue = settings[sliderIndex].minValue;
  int maxValue = settings[sliderIndex].maxValue;
  int width = SETTINGS_RIGHT_EDGE - SETTINGS_MARGIN;
  int knobX = SETTINGS_MARGIN + (value - minValue) * width / (maxValue - minValue);
  char valueText[5];
  snprintf(valueText, sizeof(valueText), "%d%%", value);
  draw_centered_text(valueText, 200, 8, colorWhite);
  gfx->fillRect(SETTINGS_MARGIN - SLIDER_KNOB_RADIUS, SLIDER_BAR_CENTER - SLIDER_KNOB_RADIUS, width + 2 * SLIDER_KNOB_RADIUS, 2 * SLIDER_KNOB_RADIUS, BLACK);
  gfx->fillRect(SETTINGS_MARGIN, SLIDER_BAR_Y, width, SLIDER_BAR_HEIGHT, colorGrey);
  gfx->fillRect(SETTINGS_MARGIN, SLIDER_BAR_Y, knobX - SETTINGS_MARGIN, SLIDER_BAR_HEIGHT, colorRed);
  fill_even_circle(knobX, SLIDER_BAR_CENTER, SLIDER_KNOB_RADIUS, colorRed);
}

void handle_slider_drag(int x) {
  int value = settings[sliderIndex].value;
  int minValue = settings[sliderIndex].minValue;
  int maxValue = settings[sliderIndex].maxValue;
  int width = SETTINGS_RIGHT_EDGE - SETTINGS_MARGIN;

  int newValue = minValue + (x - SETTINGS_MARGIN) * (maxValue - minValue) / width;

  newValue = constrain(newValue, minValue, maxValue);

  if (newValue == value) {
    return;
  }
  settings[sliderIndex].value = newValue;
  draw_slider_value();
  if (sliderIndex == SETTING_BRIGHTNESS_INDEX) {
    apply_brightness();
  } else if (sliderIndex == SETTING_VOLUME_INDEX) {
    apply_volume();
  }
}