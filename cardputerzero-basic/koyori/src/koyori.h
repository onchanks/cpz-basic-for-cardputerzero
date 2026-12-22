#pragma once
#include <cstdint>
namespace koyori {
constexpr int sampleRate=24000, maxPhones=64, exampleCount=7;
struct Input {const float* x; int n;};
using Sink=bool (*)(const int16_t*,int);
Input example(int index);
// Synchronous. Sink receives temporary PCM blocks. Only one active call.
bool render(Input input, Sink sink, bool realFFT=true);
}
