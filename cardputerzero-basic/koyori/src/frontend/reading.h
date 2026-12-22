#pragma once
#include <string>
namespace reading {
// Output buffer must hold 112 * 18 floats. Single caller only.
int convert(const std::string& text, float* output, std::string& kana,
            std::string& sequence, std::string& error,
            std::string* accent = nullptr);
}
