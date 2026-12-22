#pragma once

#include <string>
#include <vector>

namespace talkjam {

constexpr int kMaxTextBytes = 1024;

bool convert(const std::string& raw, std::string& out, std::string& err);
void split_chunks(const std::string& text, std::vector<std::string>& chunks);

} // namespace talkjam
