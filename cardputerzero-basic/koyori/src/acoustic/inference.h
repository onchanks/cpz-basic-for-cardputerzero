static void linear(const float*x,int d,const int8_t*w,const float*s,const float*b,float*y,int n){
 for(int i=0;i<n;i++){
  float sum=0;for(int j=0;j<d;j++)sum+=x[j]*(*w++);
  y[i]=sum*s[i]+b[i];
 }
}
static int encode(Example e){
 if(!e.x||e.n<1||e.n>64)return 0;
 for(int i=0;i<e.n;i++){
  auto x=e.x+18*i;
  if(!(x[0]>=0 && x[0]<sizeof(embweight)/sizeof(float)/96) || x[0]!=int(x[0]))return 0;
  for(int j=0;j<96;j++){
   float v=embweight[int(x[0])*96+j]+acbias[j];
   for(int k=0;k<17;k++)v+=acweight[j*17+k]*x[k+1];
   h[0][i][j]=v;
  }
 }
 for(int l=0;l<8;l++){
  auto a=layers[l];auto in=h[l%2];auto dest=h[1-l%2];
  for(int i=0;i<e.n;i++){
   float x[96],*y=dest[i];
   for(int j=0;j<96;j++){
    x[j]=a.db[j];for(int k=-1;k<=1;k++){
     int r=i+k*(1<<(l%4));if(r>=0&&r<e.n)x[j]+=in[r][j]*a.dw[3*j+k+1];
    }
   }
   linear(x,96,a.fc,a.scale,a.bias,y,96);
   float m=0,v=0;for(int j=0;j<96;j++){y[j]=in[i][j]+fmaxf(0,y[j]);m+=y[j];}
   m/=96;for(int j=0;j<96;j++)v+=(y[j]-m)*(y[j]-m);
   v=1/sqrtf(v/96+1e-5f);
   for(int j=0;j<96;j++)y[j]=(y[j]-m)*v*a.nw[j]+a.nb[j];
  }
 }
 int total=0;
 for(int i=0;i<e.n;i++){
  float u;linear(h[0][i],96,headweight,headweightscale,headbias,&u,1);
  lens[i]=(i==0||i==e.n-1)?22:constrain(int(expf(u*dev[0]+avg[0])+.5f),4,85);
  total+=lens[i];
 }
 return total;
}
static float* frame(int i){
 unsigned t=micros();
 if(i>=startFrame+lens[ph])startFrame+=lens[ph++];
 if(i==startFrame){
  // frame() is not reentrant; keep this off the small RP2350 stack.
  static float q[251];linear(h[0][ph],96,headweight,headweightscale,headbias,q,251);
  for(int j=1;j<251;j++)q[j]=q[j]*dev[j]+avg[j];
  for(int k=0;k<5;k++){
   float*x=q+1+50*k;points[k][0]=x[0];points[k][1]=x[1];
   linear(x+2,48,basis,basisscale,center,points[k]+2,269);
  }
 }
 float u=4.f*(i-startFrame)/(lens[ph]-1);int k=std::min(3,int(u));u-=k;
 auto at=[&](int j){return points[k][j]*(1-u)+points[k+1][j]*u;};
 ctrl[0]=constrain(expf(at(0)),91.f,649.f);
 for(int j=1;j<13;j++)ctrl[j]=constrain(at(j+1)/6,0.f,1.f);
 float norm=0;
 for(int j=13;j<270;j++){ctrl[j]=expf(at(j+1));norm+=ctrl[j]*ctrl[j];}
 float a=expf(at(1))/sqrtf(norm);for(int j=13;j<270;j++)ctrl[j]*=a;
 ptime+=micros()-t;return ctrl;
}
