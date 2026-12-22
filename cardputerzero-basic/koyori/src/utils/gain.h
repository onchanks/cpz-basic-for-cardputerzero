#pragma once
#include <cmath>
#include <stdint.h>
inline int16_t sample96(float x){
 float u=x*150.f;
 if(fabsf(u)>27000.f)u=copysignf(27000.f+5000.f*tanhf((fabsf(u)-27000.f)/5000.f),u);
 return int16_t(lrintf(u));
}
