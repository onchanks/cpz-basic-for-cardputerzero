#ifndef KOYORI_ESP_DSP
// Twiddle factors for the software FFT.  Computing cosf/sinf for every
// butterfly is far too slow on a 150 MHz Cortex-M33, so initialize once.
static float twCos[257],twSin[257];
static bool twReady=false;
static void initTwiddles(){
 if(twReady)return;
 for(int i=0;i<=256;i++){
  float a=pi*i/256;
  twCos[i]=cosf(a);twSin[i]=sinf(a);
 }
 twReady=true;
}
#endif
static void transform(int size=512){
#ifdef KOYORI_ESP_DSP
 dsps_fft2r_fc32_aes3(fft,size);
 dsps_bit_rev_fc32(fft,size);
#else
 initTwiddles();
 for(int i=1,j=0;i<size;i++){
  int b=size/2;while(j&b){j^=b;b>>=1;}j|=b;
  if(i<j){std::swap(fft[2*i],fft[2*j]);std::swap(fft[2*i+1],fft[2*j+1]);}
 }
 for(int d=1;d<size;d*=2)for(int j=0;j<d;j++){
  int t=256*j/d;
  float c=twCos[t],s=-twSin[t];
  for(int u=2*j;u<2*size;u+=4*d){
   int k=u+2*d;
   float a=fft[k]*c-fft[k+1]*s,b=fft[k]*s+fft[k+1]*c;
   fft[k]=fft[u]-a;fft[k+1]=fft[u+1]-b;fft[u]+=a;fft[u+1]+=b;
  }
 }
#endif
}
static void inverse(){
 fft[1]=fft[513]=0;
 for(int j=2;j<512;j+=2){
  fft[1024-j]=fft[j];fft[1025-j]=fft[j+1];fft[j+1]=-fft[j+1];
 }
 transform(); // real component is scaled by 512; final normalization absorbs this
}
#include "real.h"
static uint32_t mt[624];
static int mi;
static float noise(){
 int i=mi;mi=(mi+1)%624;
 uint32_t v=(mt[i]&0x80000000u)|(mt[mi]&0x7fffffffu);
 uint32_t z=mt[i]=mt[(i+397)%624]^(v>>1)^((v&1)?0x9908b0dfu:0u);
 z^=z>>11;z^=(z<<7)&0x9d2c5680u;z^=(z<<15)&0xefc60000u;z^=z>>18;
 return (z&0xffffff)/8388608.f-1;
}
static bool synth(int len,const float* input){
 auto &m=*mem;
 float *out=mem->audio;
#ifndef KOYORI_TONE
 const float *lf=reinterpret_cast<const float*>(bank);
#endif
 memset(out,0,sizeof m.audio);
 mi=0;mt[0]=47;
 for(int j=1;j<624;j++)mt[j]=1812433253u*(mt[j-1]^(mt[j-1]>>30))+j;
 // RP2350's default core0 stack is only 2 KB, and synth() is not reentrant.
 static float wind[512],mix[257];
 for(float &x:wind)x=noise();
 double phase=.5;
 for(int i=0;i<len;i++){
  float *v=frame(i);
  float hz=v[0];
  if(!(hz>90&&hz<650))return false;
  double next=phase+double(hz)*128/24000;
  for(int j=0;j<=256;j++){
   int k=band[j]+1;mix[j]=v[k]+mel[j]*(v[k+1]-v[k]);
  }
  for(int cycle=int(phase)+1;cycle<=next;cycle++){
   float pos=(cycle-phase)*24000/hz;
   int shift=int(pos+.5f);
   float angle=(shift-pos)*(2*pi/512),co=cosf(angle),si=sinf(angle),a=1,b=0,fac=1/sqrtf(hz);
   for(int j=0;j<=256;j++){
#ifdef KOYORI_TONE
    // Fundamental only, with a Gaussian peak around the first harmonic.
    float delta=(j*24000.f/512-hz)/45.f;
    float x=expf(-delta*delta),y=0;
#else
    float f=std::min(20480.f,j*6000.f/hz);int k=int(f)*2;float r=f-k*.5f;
    float x=lf[k]+r*(lf[k+2]-lf[k]),y=lf[k+1]+r*(lf[k+3]-lf[k+1]);
#endif
    float t=mix[j]*v[j+13]*fac;
    fft[2*j]=(x*a-y*b)*t;fft[2*j+1]=(x*b+y*a)*t;
    float u=a*co-b*si;b=b*co+a*si;a=u;
   }
   backward();
   float* dst=out+shift;
   for(int j=0;j<512;j++)dst[j]+=fft[(packed?1:2)*((j+256)&511)];
  }
  phase=next;
  forwardWind(wind);
  for(int j=0;j<=256;j++){
   float w=(1-mix[j])*v[13+j]*(1.f/154.91933385f);
   fft[2*j]*=w;fft[2*j+1]*=w;
  }
  backward();
  for(int j=i?0:128;j<256;j++)out[128+j]+=fft[(packed?1:2)*(128+j)]*window[j];
  memmove(wind,wind+128,384*sizeof(float));for(int j=384;j<512;j++)wind[j]=noise();

  // The first 256 samples are padding. A future pulse can start at offset 128.
  if(i>=2&&!send(out,128))return false;
  memmove(out,out+128,512*sizeof(float));
  memset(out+512,0,128*sizeof(float));

 }
 return send(out,256);
}
