#include "wordclock.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include "esphome/core/log.h"
#include "engine.h"

namespace esphome::wordclock {

namespace ui = tessera::ui;
using tessera::Font;

static const char *const TAG = "wordclock";

// A screensaver step of its own: the time in words on a grid of letters, German or English (engine.h).
//
// One object draws all letters and the four corner points in LVGL's draw event, so the layout costs one part instead of
// 125. It stands still: on_tick compares the face with the one on the glass and invalidates only the letters and points
// that changed. No timer, no animation, no font of its own; the colours are mixed from theme roles.
class ClockSaver : public tessera::Saver {
 public:
  void show(const tessera::SaverContext &c) override {
    lang_ = std::strcmp(c.options["language"] | "de", "en") ? wc::Lang::DE : wc::Lang::EN;
    south_ = std::strcmp(c.options["quarter"] | "south", "past") != 0;
    limit_ = c.options["surplus"] | 500.f;

    // The design is 800 x 800: letters 60 apart from 100 on, points 32 from the corners.
    const int side = std::min(c.width, c.height);
    pitch_ = side * 60 / 800;
    x0_ = (c.width - pitch_ * (wc::COLS - 1)) / 2;
    y0_ = (c.height - pitch_ * (wc::ROWS - 1)) / 2;
    inset_ = side * 32 / 800;
    dot_ = std::max(4, side * 14 / 800);
    font_ = Font::BODY;
    // The roles differ in size from screen to screen: take the tallest one that fits a cell.
    int tall = 0;
    for (Font f : {Font::VALUE, Font::HEADLINE, Font::TITLE, Font::BODY_LARGE}) {
      const int h = ui::line_height(f);
      if (h <= pitch_ && h > tall && ui::covers("ÜÖ", f)) font_ = f, tall = h;
    }

    pick_colours(c.options["color"] | "warm", c.night && (c.options["night"] | true));

    for (int y = 0; y < wc::ROWS; y++)
      for (int x = 0; x < wc::COLS; x++) wc::letter(lang_, x, y, text_[y][x]);

    glass_ = lv_obj_create(c.parent);
    lv_obj_remove_style_all(glass_);
    lv_obj_remove_flag(glass_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(glass_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(glass_, 0, 0);
    lv_obj_set_size(glass_, c.width, c.height);
    lv_obj_add_event_cb(glass_, [](lv_event_t *e) { static_cast<ClockSaver *>(lv_event_get_user_data(e))->draw(e); },
                        LV_EVENT_DRAW_MAIN, this);
    lv_obj_add_event_cb(glass_, [](lv_event_t *e) { static_cast<ClockSaver *>(lv_event_get_user_data(e))->glass_ = nullptr; },
                        LV_EVENT_DELETE, this);
    ESP_LOGI(TAG, "on the glass: %s%s, letters %d px apart, line %d px, umlauts %s", lang_ == wc::Lang::DE ? "de" : "en",
             lang_ == wc::Lang::DE && south_ ? " (south)" : "", pitch_, ui::line_height(font_),
             ui::covers("ÜÖ", font_) ? "yes" : "MISSING");
  }

  ~ClockSaver() override {
    if (glass_) lv_obj_remove_event_cb_with_user_data(glass_, nullptr, this);  // the glass may outlive this object
  }

  // The step's entity: the surplus. A number is watts (kW by its unit), "on" counts as surplus; anything else, such as
  // sun.sun or an unavailable sensor, leaves the sun word dark.
  void on_state(JsonObjectConst data) override {
    const char *state = data["state"] | "";
    char *end = nullptr;
    float watts = std::strtof(state, &end);
    if (end != state && *end == '\0') {
      if (!std::strcmp(data["attributes"]["unit_of_measurement"] | "", "kW")) watts *= 1000.f;
      sun_ = wc::surplus(sun_, watts, limit_);
    } else {
      sun_ = !std::strcmp(state, "on");
    }
    update();
  }

  void on_tick(uint32_t epoch) override {
    if (!epoch) return;  // no time yet: every letter stays dim
    const tessera::LocalTime t = tessera::local_time(epoch);
    hour_ = t.hour;
    minute_ = t.minute;
    update();
  }

 private:
  void pick_colours(const char *name, bool night) {
    const lv_color_t ink = ui::color(theme::INK), amber = ui::color(theme::MARK_AMBER);
    lit_ = lv_color_mix(amber, ink, 45);  // warm white
    if (!std::strcmp(name, "white")) lit_ = ink;
    else if (!std::strcmp(name, "amber")) lit_ = amber;
    else if (!std::strcmp(name, "green")) lit_ = ui::color(theme::MARK_GREEN);
    else if (!std::strcmp(name, "blue")) lit_ = ui::color(theme::MARK_BLUE);
    else if (!std::strcmp(name, "purple")) lit_ = ui::color(theme::MARK_PURPLE);
    else if (!std::strcmp(name, "accent")) lit_ = ui::color(theme::ACCENT);
    // The sun word is amber; in an amber clock it takes green so that it still stands out.
    sunny_ = std::strcmp(name, "amber") ? amber : ui::color(theme::MARK_GREEN);
    const lv_color_t black = lv_color_black();
    unlit_ = lv_color_mix(ink, black, 46);
    if (night) {
      lit_ = lv_color_mix(lit_, black, 120);
      sunny_ = lv_color_mix(sunny_, black, 120);
      unlit_ = lv_color_mix(ink, black, 22);
    }
  }

  lv_area_t cell(int x, int y) const {
    const int cx = x0_ + x * pitch_, cy = y0_ + y * pitch_;
    return {cx - pitch_ / 2, cy - pitch_ / 2, cx + pitch_ / 2 - 1, cy + pitch_ / 2 - 1};
  }

  lv_area_t point(int i, int w, int h) const {  // top left, top right, bottom right, bottom left
    const int cx = i == 1 || i == 2 ? w - inset_ : inset_, cy = i >= 2 ? h - inset_ : inset_;
    return {cx - dot_ / 2, cy - dot_ / 2, cx - dot_ / 2 + dot_ - 1, cy - dot_ / 2 + dot_ - 1};
  }

  // Show again only what changed.
  void update() {
    if (hour_ < 0 || !glass_) return;
    const wc::Face next = wc::face(lang_, south_, hour_, minute_, sun_);
    lv_area_t at;
    lv_obj_get_coords(glass_, &at);
    auto again = [&](lv_area_t a) {
      a.x1 += at.x1, a.x2 += at.x1, a.y1 += at.y1, a.y2 += at.y1;
      lv_obj_invalidate_area(glass_, &a);
    };
    for (int y = 0; y < wc::ROWS; y++)
      for (int x = 0; x < wc::COLS; x++)
        if (next.on(x, y) != face_.on(x, y)) again(cell(x, y));
    for (int i = 0; i < 4; i++)
      if ((i < next.dots) != (i < face_.dots)) again(point(i, lv_area_get_width(&at), lv_area_get_height(&at)));
    face_ = next;
  }

  void draw(lv_event_t *event) {
    lv_layer_t *layer = lv_event_get_layer(event);
    lv_area_t at;
    lv_obj_get_coords(glass_, &at);
    const lv_area_t clip = layer->_clip_area;
    auto seen = [&](lv_area_t &a) {
      a.x1 += at.x1, a.x2 += at.x1, a.y1 += at.y1, a.y2 += at.y1;
      return a.x2 >= clip.x1 && a.x1 <= clip.x2 && a.y2 >= clip.y1 && a.y1 <= clip.y2;
    };
    const lv_font_t *font = ui::font(font_);
    if (!font) return;
    lv_draw_label_dsc_t label;
    lv_draw_label_dsc_init(&label);
    label.font = font;
    label.align = LV_TEXT_ALIGN_CENTER;
    const int line = lv_font_get_line_height(font);
    for (int y = 0; y < wc::ROWS; y++)
      for (int x = 0; x < wc::COLS; x++) {
        lv_area_t a = cell(x, y);
        if (!seen(a)) continue;
        a.y1 += (pitch_ - line) / 2;
        a.y2 = a.y1 + line - 1;
        label.color = !face_.on(x, y) ? unlit_ : y >= wc::TIME_ROWS ? sunny_ : lit_;
        label.text = text_[y][x];
        lv_draw_label(layer, &label, &a);
      }
    lv_draw_rect_dsc_t dot;
    lv_draw_rect_dsc_init(&dot);
    dot.radius = LV_RADIUS_CIRCLE;
    for (int i = 0; i < 4; i++) {
      lv_area_t a = point(i, lv_area_get_width(&at), lv_area_get_height(&at));
      if (!seen(a)) continue;
      dot.bg_color = i < face_.dots ? lit_ : unlit_;
      lv_draw_rect(layer, &dot, &a);
    }
  }

  lv_obj_t *glass_ = nullptr;
  wc::Face face_{};
  wc::Lang lang_ = wc::Lang::DE;
  bool south_ = true, sun_ = false;
  int hour_ = -1, minute_ = 0;
  int pitch_ = 36, x0_ = 0, y0_ = 0, inset_ = 0, dot_ = 0;
  float limit_ = 500.f;
  Font font_ = Font::BODY;
  lv_color_t lit_{}, sunny_{}, unlit_{};
  char text_[wc::ROWS][wc::COLS][3] = {};
};

void Wordclock::setup() {
  add_saver("clock", tessera::SaverStep::OWN, []() { return new ClockSaver(); });
}

}  // namespace esphome::wordclock
