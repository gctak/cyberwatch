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
