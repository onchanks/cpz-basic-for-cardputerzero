#pragma once
#include "koyori.h"
#include <string>

namespace koyori {
// Keep this object off small task stacks. One active synthesis at a time.
class Voice {
 public:
  bool prepare(const std::string& text);
  bool play(Sink sink);
  bool say(const std::string& text, Sink sink) { return prepare(text) && play(sink); }
  int phoneCount() const { return count_; }
  const std::string& kana() const { return kana_; }
  const std::string& phones() const { return phones_; }
  const std::string& accent() const { return accent_; }
  const std::string& error() const { return error_; }

 private:
  float features_[112 * 18];  // reading::convert may write more than Nano accepts.
  int count_ = 0;
  bool playing_ = false;
  std::string kana_, phones_, accent_, error_;
};
}
