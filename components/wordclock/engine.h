#pragma once
// Which letters of the word clock are lit: free of LVGL and ESPHome, so the same code runs in the plugin and in the
// host test (test/). A grid is 11 columns by 11 rows: ten rows of the time, the last one holds the sun word.
#include <cstdint>
#include <cstring>

namespace wc {

constexpr int COLS = 11, ROWS = 11, TIME_ROWS = 10;

enum class Lang : uint8_t { DE, EN };

static const char *const GRID_DE[ROWS] = {"ESKISTAFÜNF", "ZEHNZWANZIG", "DREIVIERTEL", "VORFUNKNACH",
                                          "HALBAELFÜNF", "EINSXAMZWEI", "DREIPMJVIER", "SECHSNLACHT",
                                          "SIEBENZWÖLF", "ZEHNEUNKUHR", "PSONNEXKQTM"};
static const char *const GRID_EN[ROWS] = {"ITLISASAMPM", "ACQUARTERDC", "TWENTYFIVEX", "HALFSTENFTO",
                                          "PASTERUNINE", "ONESIXTHREE", "FOURFIVETWO", "EIGHTELEVEN",
                                          "SEVENTWELVE", "TENSEOCLOCK", "PSUNAXKRQMB"};

struct Word {
  uint8_t row, col, len;  // len in letters, not bytes
};

struct Face {
  uint16_t lit[ROWS] = {};  // bit x: the letter in column x shines
  uint8_t dots = 0;         // corner points: the minutes past the last five
  void set(Word w) { lit[w.row] |= (uint16_t) (((1u << w.len) - 1u) << w.col); }
  bool on(int x, int y) const { return (lit[y] >> x) & 1u; }
};

// The UTF-8 letter in column x of a row, as a text of its own (out: at least 3 bytes).
inline void letter(Lang lang, int x, int y, char *out) {
  const char *p = (lang == Lang::DE ? GRID_DE : GRID_EN)[y];
  for (int i = 0; i < x; i++) p += (static_cast<uint8_t>(*p) >= 0xC0) ? 2 : 1;
  const int n = (static_cast<uint8_t>(*p) >= 0xC0) ? 2 : 1;
  std::memcpy(out, p, n);
  out[n] = 0;
}

inline void german(Face &f, int hour, int minute, bool south) {
  static const Word ES{0, 0, 2}, IST{0, 3, 3}, M5{0, 7, 4}, M10{1, 0, 4}, M20{1, 4, 7}, DREIVIERTEL{2, 0, 11},
      VIERTEL{2, 4, 7}, VOR{3, 0, 3}, NACH{3, 7, 4}, HALB{4, 0, 4}, EIN{5, 0, 3}, UHR{9, 8, 3};
  static const Word HOUR[12] = {{8, 6, 5},  {5, 0, 4}, {5, 7, 4}, {6, 0, 4}, {6, 7, 4}, {4, 7, 4},
                                {7, 0, 5},  {8, 0, 6}, {7, 7, 4}, {9, 3, 4}, {9, 0, 4}, {4, 5, 3}};
  const int five = minute / 5;
  int next = 0;  // 1: the words name the coming hour
  f.set(ES);
  f.set(IST);
  switch (five) {
    case 0: f.set(UHR); break;
    case 1: f.set(M5), f.set(NACH); break;
    case 2: f.set(M10), f.set(NACH); break;
    case 3:
      f.set(VIERTEL);
      if (south) next = 1; else f.set(NACH);
      break;
    case 4: f.set(M20), f.set(NACH); break;
    case 5: f.set(M5), f.set(VOR), f.set(HALB), next = 1; break;
    case 6: f.set(HALB), next = 1; break;
    case 7: f.set(M5), f.set(NACH), f.set(HALB), next = 1; break;
    case 8: f.set(M20), f.set(VOR), next = 1; break;
    case 9:
      if (south) f.set(DREIVIERTEL); else f.set(VIERTEL), f.set(VOR);
      next = 1;
      break;
    case 10: f.set(M10), f.set(VOR), next = 1; break;
    case 11: f.set(M5), f.set(VOR), next = 1; break;
  }
  const int h = (hour + next) % 12;
  f.set(five == 0 && h == 1 ? EIN : HOUR[h]);  // "ein Uhr", but "fünf nach eins"
}

inline void english(Face &f, int hour, int minute) {
  static const Word IT{0, 0, 2}, IS{0, 3, 2}, A{1, 0, 1}, QUARTER{1, 2, 7}, TWENTY{2, 0, 6}, M5{2, 6, 4},
      HALF{3, 0, 4}, M10{3, 5, 3}, TO{3, 9, 2}, PAST{4, 0, 4}, OCLOCK{9, 5, 6};
  static const Word HOUR[12] = {{8, 5, 6}, {5, 0, 3}, {6, 8, 3}, {5, 6, 5}, {6, 0, 4}, {6, 4, 4},
                                {5, 3, 3}, {8, 0, 5}, {7, 0, 5}, {4, 7, 4}, {9, 0, 3}, {7, 5, 6}};
  const int five = minute / 5;
  f.set(IT);
  f.set(IS);
  // Minutes to or from the hour: 0, 5, 10, 15, 20, 25, 30.
  switch (five <= 6 ? five : 12 - five) {
    case 1: f.set(M5); break;
    case 2: f.set(M10); break;
    case 3: f.set(A), f.set(QUARTER); break;
    case 4: f.set(TWENTY); break;
    case 5: f.set(TWENTY), f.set(M5); break;
    case 6: f.set(HALF); break;
  }
  if (five == 0) f.set(OCLOCK);
  else f.set(five <= 6 ? PAST : TO);
  f.set(HOUR[(hour + (five > 6 ? 1 : 0)) % 12]);
}

// hour 0..23, minute 0..59. `south` (German only): "viertel zehn", "dreiviertel zehn" for 9:15 and 9:45.
inline Face face(Lang lang, bool south, int hour, int minute, bool sun) {
  Face f;
  if (lang == Lang::DE) german(f, hour, minute, south);
  else english(f, hour, minute);
  f.dots = (uint8_t) (minute % 5);
  if (sun) f.set(lang == Lang::DE ? Word{10, 1, 5} : Word{10, 1, 3});
  return f;
}

// The sun word: on from `limit`, off again only below 80 % of it, so it does not flicker around the limit.
inline bool surplus(bool was, float watts, float limit) { return watts >= (was ? limit * 0.8f : limit); }

}  // namespace wc
