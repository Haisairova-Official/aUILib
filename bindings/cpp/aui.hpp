#pragma once
#include "aui_route.h"
#include "aui_widgets.h"
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace aui {
class Canvas {
  int w_, h_;
  std::vector<uint32_t> pixels_;

public:
  Canvas(int w, int h, uint32_t bg = 0xff000000) : w_(w), h_(h) {
    if (w <= 0 || h <= 0 || w > 16384 || h > 16384)
      throw std::invalid_argument("dimensions");
    pixels_.assign(w * h, bg);
  }
  const std::vector<uint32_t> &pixels() const { return pixels_; }
  void round(AuiRect r, int radius, uint32_t color) {
    if (pixels_.empty() || r.x < -16384 || r.x > 16384 || r.y < -16384 ||
        r.y > 16384 || r.w < 0 || r.h < 0 || r.w > 16384 || r.h > 16384 ||
        radius < 0 || radius > 16384)
      throw std::invalid_argument("rectangle");
    AuiSurface s{pixels_.data(), w_, h_, w_};
    aui_round(&s, &r, radius, color);
  }
};
class Editor {
  std::vector<char> buffer_;
  AuiEdit state_{};

public:
  explicit Editor(int capacity = 4096) {
    if (capacity <= 0)
      throw std::invalid_argument("capacity");
    buffer_.resize(capacity);
    aui_edit_init(&state_, buffer_.data(), capacity);
  }
  Editor(const Editor &) = delete;
  Editor &operator=(const Editor &) = delete;
  bool insert(std::string_view text) {
    if (text.size() >= buffer_.size() ||
        text.find('\0') != std::string_view::npos)
      return false;
    return aui_edit_insert(&state_, std::string(text).c_str()) != 0;
  }
  void key(int cmd, bool extend = false) { aui_edit_key(&state_, cmd, extend); }
  std::string_view text() const {
    return {buffer_.data(), static_cast<size_t>(state_.length)};
  }
};
} // namespace aui
