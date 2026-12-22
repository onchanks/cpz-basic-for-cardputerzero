#include "KoyoriVoice.h"
#include "frontend/reading.h"

namespace koyori {
bool Voice::prepare(const std::string& text) {
  if (playing_) return false;
  count_ = 0;
  const int n = reading::convert(text, features_, kana_, phones_, error_, &accent_);
  if (!n) return false;
  if (n > maxPhones) {
    error_ = "over 64 phones; split the sentence";
    return false;
  }
  count_ = n;
  return true;
}

bool Voice::play(Sink sink) {
  if (playing_) return false;
  if (!count_) {
    error_ = "no prepared speech";
    return false;
  }
  error_.clear();
  playing_ = true;
  const bool ok = render({features_, count_}, sink);
  playing_ = false;
  if (!ok) error_ = "render or PCM sink failed";
  return ok;
}
}
