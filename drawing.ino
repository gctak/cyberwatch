// CyberWatch - Copyright (C) 2026 Giovanna Cardoso Takingami
// Licensed under the GNU GPL v3.0. See the LICENSE file for details.

void fill_even_circle(int cx, int cy, int r, uint16_t color) {
  for (int d = -r; d <= r; d += 2) {
    int w = sqrt((r * r) - (d * d));
    gfx->fillRect(cx - w, cy + d, 2 * w, 2, color);
  }
}

void draw_even_line(int x1, int y1, int x2, int y2, uint16_t color) {
  int dx = x2 - x1;                   // quanto anda na horizontal
  int dy = y2 - y1;                   // quanto anda na vertical
  int steps = max(abs(dx), abs(dy));  // quantos passos: o maior dos dois

  if (steps == 0) {
    gfx->fillRect(x1 & ~1, y1 & ~1, 2, 2, color);
    return;
  }

  for (int i = 0; i <= steps; i++) {
    int x = x1 + dx * i / steps;
    int y = y1 + dy * i / steps;
    gfx->fillRect(x & ~1, y & ~1, 2, 2, color);
  }
}

void draw_even_arc(int cx, int cy, int r, uint16_t color) {
  int limit = r * 7 / 10;
  for (int d = -limit; d <= limit; d += 2) {
    int h = sqrt((r * r) - (d * d));
    gfx->fillRect((cx + d) & ~1, (cy - h) & ~1, 2, 2, color);
  }
}

void draw_centered_text(const char* text, int y, int fontSize, uint16_t color) {
  int maxChars = (LCD_WIDTH / fontSize + 1) / 6;
  int height = (8 * fontSize) & ~1;  // 8 linhas: a 8ª é das perninhas (g, j, p, q, y) e da vírgula
  int textChars = strlen(text);
  const char* textEnding = "";
  if (textChars > maxChars) {
    textChars = maxChars - 3;
    textEnding = "...";
  }
  int totalChars = textChars + strlen(textEnding);
  int width = (6 * totalChars - 1) * fontSize;
  int x = ((LCD_WIDTH - width) / 2) & ~1;
  gfx->fillRect(0, y, x, height, BLACK);                                // ponta esquerda
  gfx->fillRect(x + width, y, LCD_WIDTH - (x + width), height, BLACK);  // ponta direita
  gfx->setTextSize(fontSize);
  gfx->setTextColor(color, BLACK);
  gfx->setCursor(x, y);
  gfx->printf("%.*s%s", textChars, text, textEnding);
}

void draw_right_triangle(int x, int y, int h, uint16_t color) {
  for (int dx = 0; dx < h; dx += 2) {
    int inset = (dx / 2) & ~1;
    gfx->fillRect(x + dx, y + inset, 2, h - (2 * inset), color);
  }
}

void draw_pause_icon(int x, int y, int h, uint16_t color) {
  int barWidth = (h * 3 / 8) & ~1;
  int gap = h - (barWidth * 2);
  gfx->fillRect(x, y, barWidth, h, color);
  gfx->fillRect(x + gap + barWidth, y, barWidth, h, color);
}

void draw_left_triangle(int x, int y, int h, uint16_t color) {
  for (int dx = 0; dx < h; dx += 2) {
    int inset = (dx / 2) & ~1;
    gfx->fillRect(x + h - 2 - dx, y + inset, 2, h - (2 * inset), color);
  }
}

void draw_button(const char* text, int x, int y, uint16_t color) {
  gfx->fillRect(x, y, FORGET_BUTTON_WIDTH, FORGET_BUTTON_HEIGHT, color);
  gfx->fillRect(x + 2, y + 2, FORGET_BUTTON_WIDTH - 4, FORGET_BUTTON_HEIGHT - 4, BLACK);
  int textWidth = ((6 * strlen(text) - 1) * 2);
  int textX = (x + (FORGET_BUTTON_WIDTH - textWidth) / 2) & ~1;
  int textY = (y + (FORGET_BUTTON_HEIGHT - 14) / 2) & ~1;
  gfx->setCursor(textX, textY);
  gfx->setTextSize(2);
  gfx->setTextColor(color);
  gfx->print(text);
}