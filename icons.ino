// CyberWatch - Copyright (C) 2026 Giovanna Cardoso Takingami
// Licensed under the GNU GPL v3.0. See the LICENSE file for details.

void draw_bluetooth_icon(int x, int y, uint16_t color) {
  draw_even_line(x + 6, y + 0, x + 6, y + 20, color);    // 1: reta do meio
  draw_even_line(x + 6, y + 0, x + 12, y + 5, color);    // 2: topo → ponta de cima
  draw_even_line(x + 12, y + 5, x + 0, y + 15, color);   // 3: ponta → perna
  draw_even_line(x + 6, y + 20, x + 12, y + 15, color);  // 4: base → ponta
  draw_even_line(x + 12, y + 15, x + 0, y + 5, color);   // 5: ponta → perna
}

void draw_wifi_icon(int cx, int cy, uint16_t color) {
  draw_even_arc(cx, cy, 20, color);
  draw_even_arc(cx, cy, 14, color);
  draw_even_arc(cx, cy, 8, color);
  gfx->fillRect(cx - 2, cy - 2, 4, 4, color);
}

void draw_arrow_up(int x, int y, uint16_t color) {
  draw_even_line(x + 0, y + 6, x + 6, y + 0, color);
  draw_even_line(x + 6, y + 0, x + 12, y + 6, color);
}

void draw_arrow_down(int x, int y, uint16_t color) {
  draw_even_line(x + 0, y + 0, x + 6, y + 6, color);
  draw_even_line(x + 6, y + 6, x + 12, y + 0, color);
}

void draw_arrow_left(int x, int y, uint16_t color) {
  draw_even_line(x + 6, y + 0, x + 0, y + 6, color);
  draw_even_line(x + 0, y + 6, x + 6, y + 12, color);
}

void draw_arrow_right(int x, int y, uint16_t color) {
  draw_even_line(x + 0, y + 0, x + 6, y + 6, color);
  draw_even_line(x + 6, y + 6, x + 0, y + 12, color);
}

void draw_mini_server(int x, int y, uint16_t color, uint16_t ledColor) {
  gfx->fillRect(x, y, 20, 8, color);
  gfx->fillRect(x + 2, y + 2, 16, 4, BLACK);

  gfx->fillRect(x, y + 10, 20, 8, color);
  gfx->fillRect(x + 2, y + 12, 16, 4, BLACK);

  gfx->fillRect(x + 8, y + 24, 4, 4, ledColor);
}
