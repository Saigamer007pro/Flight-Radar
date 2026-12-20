// A tiny JSON reader that takes one character at a time, so a long answer
// from the internet never has to fit in memory.
#pragma once
#include <stdint.h>
#include <string.h>

// Handler needs:
//   void value(int depth, const char* parent, const char* key, const char* text)
//   void objectEnd(int depth)
// depth is how many { and [ are open, parent is the name of the object it is in.
template <class Handler>
class Json {
  static constexpr int DEEP = 8, LEN = 40;
  Handler& out_;
  char key_[DEEP][LEN] = {};
  char tok_[LEN] = {};
  int depth_ = 0, n_ = 0, skip_ = 0;
  bool inStr_ = false, esc_ = false, have_ = false;

  void put(char c) { if (n_ < LEN - 1) tok_[n_++] = c; }
  const char* name(int d) const { return d >= 0 && d < DEEP ? key_[d] : ""; }
  void flush() {
    if (have_ || n_) {
      tok_[n_] = 0;
      out_.value(depth_, name(depth_ - 1), name(depth_), tok_);
    }
    n_ = 0;
    have_ = false;
  }

 public:
  explicit Json(Handler& h) : out_(h) {}

  void push(char c) {
    if (inStr_) {
      if (skip_) { skip_--; return; }
      if (esc_) {
        esc_ = false;
        if (c == 'u') { skip_ = 4; put('?'); }
        else put(c == 'n' || c == 't' ? ' ' : c);
      } else if (c == '\\') esc_ = true;
      else if (c == '"') { inStr_ = false; have_ = true; }
      else if ((uint8_t)c >= 0xC0) put('?');       // one ? for each accented letter
      else if ((uint8_t)c < 0x80) put(c);
      return;
    }
    switch (c) {
      case '"': inStr_ = true; n_ = 0; break;
      case ':':
        tok_[n_] = 0;
        if (depth_ < DEEP) strcpy(key_[depth_], tok_);
        n_ = 0;
        have_ = false;
        break;
      case ',': flush(); break;
      case '{': case '[':
        n_ = 0;
        have_ = false;
        depth_++;
        if (depth_ < DEEP) key_[depth_][0] = 0;
        break;
      case '}': case ']':
        flush();
        if (c == '}') out_.objectEnd(depth_);
        if (depth_) depth_--;
        break;
      case ' ': case '\r': case '\n': case '\t': break;
      default: put(c);
    }
  }
};
