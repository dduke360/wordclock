// Prints what the clock shows for every minute of 12 hours, as read from the glass: row by row, left to right, a
// space wherever an unlit letter or a new row lies between two lit ones. test_times.py compares it.
#include <cstdio>
#include <string>
#include "../components/wordclock/engine.h"

static std::string read(wc::Lang lang, const wc::Face &f, int from, int to) {
  std::string out;
  for (int y = from; y < to; y++) {
    bool gap = true;
    for (int x = 0; x < wc::COLS; x++) {
      if (!f.on(x, y)) { gap = true; continue; }
      char c[3];
      wc::letter(lang, x, y, c);
      if (gap && !out.empty()) out += ' ';
      gap = false;
      out += c;
    }
  }
  return out;
}

int main() {
  for (int mode = 0; mode < 3; mode++)
    for (int h = 0; h < 24; h++)
      for (int m = 0; m < 60; m++)
        for (int sun = 0; sun < 2; sun++) {
          const wc::Lang lang = mode == 2 ? wc::Lang::EN : wc::Lang::DE;
          const wc::Face f = wc::face(lang, mode == 0, h, m, sun);
          std::printf("%s|%d|%d|%d|%s|%d|%s\n", mode == 0 ? "de-south" : mode == 1 ? "de" : "en", h, m, sun,
                      read(lang, f, 0, wc::TIME_ROWS).c_str(), f.dots, read(lang, f, wc::TIME_ROWS, wc::ROWS).c_str());
        }
  // Every row has exactly 11 letters.
  for (auto *grid : {wc::GRID_DE, wc::GRID_EN})
    for (int y = 0; y < wc::ROWS; y++) {
      int n = 0;
      for (const char *p = grid[y]; *p; p++) n += (static_cast<unsigned char>(*p) & 0xC0) != 0x80;
      if (n != wc::COLS) { std::fprintf(stderr, "row %d has %d letters\n", y, n); return 1; }
    }
  if (wc::surplus(false, 499, 500) || !wc::surplus(false, 500, 500) || !wc::surplus(true, 400, 500) ||
      wc::surplus(true, 399, 500)) { std::fprintf(stderr, "surplus limit\n"); return 1; }
  return 0;
}
