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

void draw_music_icon(int x, int y, uint16_t color) {
  gfx->fillRect(x + 4, y + 0, 16, 4, color);   // barra de cima
  gfx->fillRect(x + 4, y + 0, 2, 12, color);   // haste esquerda
  gfx->fillRect(x + 18, y + 0, 2, 12, color);  // haste direita
  gfx->fillRect(x + 0, y + 12, 6, 6, color);   // cabeça esquerda
  gfx->fillRect(x + 14, y + 12, 6, 6, color);  //cabeça direita
}

void draw_bell_icon(int x, int y, uint16_t color) {
  gfx->fillRect(x + 4, y + 0, 8, 2, color);    // topo
  gfx->fillRect(x + 2, y + 2, 12, 8, color);   // corpo
  gfx->fillRect(x + 0, y + 10, 16, 2, color);  // boca
  gfx->fillRect(x + 6, y + 14, 4, 2, color);   // bandalo
}

void draw_gear_icon(int x, int y, uint16_t color) {
  gfx->fillRect(x + 2, y + 2, 12, 12, color);  // corpo
  gfx->fillRect(x + 6, y + 0, 4, 2, color);    // dente de cima
  gfx->fillRect(x + 6, y + 14, 4, 2, color);   // dente de baixo
  gfx->fillRect(x + 0, y + 6, 2, 4, color);    // dente da esquerda
  gfx->fillRect(x + 14, y + 6, 2, 4, color);   // dente da direita
  gfx->fillRect(x + 6, y + 6, 4, 4, BLACK);    // furo
}

void draw_play_pause_button(int cx, int cy, int r, bool playing) {
  fill_even_circle(cx, cy, r, colorWhite);
  fill_even_circle(cx, cy, r - 4, BLACK);
  int size = r - 8;
  if (playing) {
    draw_pause_icon((cx - size / 2) & ~1, (cy - size / 2) & ~1, size, colorWhite);
  } else {
    int nudge = size / 10;  // o ▶ "pesa" pra esquerda: empurra um pouco pra direita pra parecer centralizado
    draw_right_triangle(((cx - size / 2) + nudge) & ~1, (cy - size / 2) & ~1, size, colorWhite);
  }
}

void draw_previous_icon(int x, int y, int h, uint16_t color) {
  int barWidth = (h / 8) & ~1;
  gfx->fillRect(x, y, barWidth, h, color);
  draw_left_triangle(x + barWidth, y, h, color);
}

void draw_next_icon(int x, int y, int h, uint16_t color) {
  int barWidth = (h / 8) & ~1;
  draw_right_triangle(x, y, h, color);
  gfx->fillRect(x + h, y, barWidth, h, color);
}