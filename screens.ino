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
  draw_bell_icon(196, 86, colorGrey);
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
  currentPage = CLOCK_PAGE_ID;
  gfx->fillRect(0, 60, LCD_WIDTH, LCD_HEIGHT - 60, BLACK);
  show_date();
  show_time();
  show_navigation_arrows();
}

void show_media_info() {
  const int titleY = 192;
  const int titleSize = 3;
  gfx->fillRect(0, titleY, LCD_WIDTH, 32, BLACK);

  int titleChars = strlen(trackTitle);
  const char* titleEnding = "";
  if (titleChars > 17) {
    titleChars = 14;
    titleEnding = "...";
  }
  int totalChars = titleChars + strlen(titleEnding);
  int width = (6 * totalChars - 1) * titleSize;
  int x = ((LCD_WIDTH - width) / 2) & ~1;
  gfx->setTextSize(titleSize);
  gfx->setTextColor(colorWhite, BLACK);
  gfx->setCursor(x, titleY);
  gfx->printf("%.*s%s", titleChars, trackTitle, titleEnding);
}

void show_media_page() {
  currentPage = MEDIA_PAGE_ID;
  gfx->fillRect(0, 60, LCD_WIDTH, LCD_HEIGHT - 60, BLACK);
  draw_arrow_left(30, 282, colorGrey);
  show_media_info();
}