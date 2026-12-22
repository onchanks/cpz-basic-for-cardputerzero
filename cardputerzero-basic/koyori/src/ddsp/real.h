static bool packed;
static unsigned fftTime,invTime,ninv,nfft;
static float sn[129];
static void initReal(){
 for(int j=0;j<=128;j++)sn[j]=sinf(j*pi/256);
}
static void forwardWind(const float*wind){
 unsigned t=micros();
 if(!packed){
  for(int j=0;j<512;j++){fft[2*j]=wind[j];fft[2*j+1]=0;}
  transform();
 }else{
  memcpy(fft,wind,512*sizeof(float));
  transform(256);
  float a=fft[0],b=fft[1];
  fft[0]=a+b;fft[512]=a-b;fft[1]=fft[513]=0;
  for(int k=1;k<=128;k++){
   float *p=fft+2*k,*q=fft+512-2*k;
   float sr=p[0]+q[0],si=p[1]-q[1],dr=p[0]-q[0],di=p[1]+q[1];
   float c=sn[128-k],s=sn[k],r=c*di-s*dr,i=-c*dr-s*di;
   p[0]=.5f*(sr+r);p[1]=.5f*(si+i);
   q[0]=.5f*(sr-r);q[1]=.5f*(i-si);
  }
 }
 fftTime+=micros()-t;nfft++;
}
static void backward(){
 unsigned t=micros();
 if(!packed)inverse();
 else{
  // Conjugate twice the packed spectrum for an unnormalised 512-point inverse.
  float a=fft[0],b=fft[512];fft[0]=a+b;fft[1]=b-a;
  for(int k=1;k<=128;k++){
   float *p=fft+2*k,*q=fft+512-2*k;
   float sr=p[0]+q[0],si=p[1]-q[1],dr=p[0]-q[0],di=p[1]+q[1];
   float c=sn[128-k],s=sn[k],r=-s*dr-c*di,i=c*dr-s*di;
   p[0]=sr+r;p[1]=-si-i;q[0]=sr-r;q[1]=si-i;
  }
  transform(256);
  for(int j=1;j<512;j+=2)fft[j]=-fft[j];
 }
 invTime+=micros()-t;ninv++;
}
