#include "koyori.h"
#include "utils/gain.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <cstdlib>
#if defined(KOYORI_PSRAM_HEAP)
#include <esp_heap_caps.h>
#endif
#ifdef KOYORI_ESP_DSP
#include "../mcu/esp32s3/library/fft.h"
#else
static unsigned micros(){ return 0; }
template<class T> T constrain(T x,T lo,T hi){return std::max(lo,std::min(x,hi));}

#endif
struct Layer{const float *dw,*db;const int8_t* fc;const float *scale,*bias,*nw,*nb;};
using Example=koyori::Input;
#ifdef KOYORI_TONE
#include "acoustic/tone.h"
#else
#include "../models/nano/model.inc"
#include "../models/nano/lf.inc"
static_assert(sizeof(examples)/sizeof(Example)==7,"Expected seven demo inputs");
#endif
constexpr float pi=3.141592653589793f;
struct Mem{float audio[640];} storage,*mem=&storage;
alignas(16) static float fft[1024];
static float mel[257],window[256],points[5][271],ctrl[270];
static int band[257],lens[64],ph,startFrame;
static unsigned ptime;
// h[2][64][96] is ~49 KB of floats; allocate it at runtime so builds with a
// small static DRAM budget (e.g. M5Stack Core2) still link.  PSRAM is used
// when KOYORI_PSRAM_HEAP is set, plain malloc otherwise.  Every element is
// written before it is read, so heap garbage is harmless.
static float (*h)[64][96];
static bool alloc_h(){
 if(h)return true;
#ifdef KOYORI_PSRAM_HEAP
 h=(float(*)[64][96])heap_caps_malloc(sizeof(float)*2*64*96,MALLOC_CAP_8BIT|MALLOC_CAP_SPIRAM);
 if(!h)h=(float(*)[64][96])malloc(sizeof(float)*2*64*96);
#else
 h=(float(*)[64][96])malloc(sizeof(float)*2*64*96);
#endif
 return h!=nullptr;
}
#include "acoustic/inference.h"
static koyori::Sink callback;
static bool send(const float* x,int n){
 int16_t block[256];
 if(n>256)return false;
 for(int j=0;j<n;j++){
  if(!std::isfinite(x[j]))return false;
  block[j]=sample96(x[j]);
 }
 return callback(block,n);
}
#include "ddsp/dsp.h"
static void initAudio(){
#ifdef KOYORI_TONE
 initTone();
#endif
 initReal();
 for(int j=0;j<=256;j++){
  float m=11*log1pf(j*(24000.f/512/700))/log1pf(12000.f/700);
  band[j]=std::min(10,int(m));mel[j]=m-band[j];
  if(j<256)window[j]=.5f-.5f*cosf(pi*j/128);
 }
}

koyori::Input koyori::example(int i){
 return i>=0&&i<exampleCount ? examples[i] : Input{nullptr,0};
}
bool koyori::render(Input e,Sink sink,bool realFFT){
 static bool initialized=false;
 if(!sink || callback || !e.x || e.n<1 || e.n>maxPhones)return false;
 if(!initialized){
#ifdef KOYORI_ESP_DSP
  if(dsps_fft2r_init_fc32(nullptr,512)!=0)return false;
#endif
  if(!alloc_h())return false;
  initAudio();initialized=true;
 }
 packed=realFFT;ph=startFrame=0;
 callback=sink;
 int len=encode(e);
 bool ok=len>0 && synth(len,e.x);
 callback=nullptr;
 return ok;
}
