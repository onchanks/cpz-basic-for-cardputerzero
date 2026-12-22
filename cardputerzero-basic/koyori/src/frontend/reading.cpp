#include <cstdint>
#include "reading.h"
namespace micro { constexpr int limit=112; }
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <cctype>
#include <memory>
#include <new>

namespace reading {
namespace {
struct Mora {const char32_t* key; const char *c,*v;};
struct Word {const char *key,*value;};
#include "../../models/frontend/reading.inc"
using std::string;
using Text=std::u32string;
constexpr int cap=micro::limit, C=44;
bool contains(const Text& set,char32_t c){return set.find(c)!=Text::npos;}
bool digit(char32_t c){return c>='0'&&c<='9';}
bool alpha(char32_t c){return c<128 && std::isalpha(int(c));}
string utf(char32_t c){
 if(c<128)return string(1,char(c));
 string r;
 if(c>=65536)r+=char(240|(c>>18));
 if(c>=2048)r+=char((c>=65536?128:224)|((c>>12)&63));
 r+=char((c>=2048?128:192)|((c>>6)&63));
 return r+char(128|(c&63));
}
bool decode(const string& s,Text& out){
 for(size_t i=0;i<s.size();){
  unsigned b=(unsigned char)s[i++];
  int n=b<128?0:b<194?-1:b<224?1:b<240?2:b<=244?3:-1;
  if(n<0||i+n>s.size())return false;
  char32_t c=n?b&(127>>(n+1)):b;
  for(int j=0;j<n;j++){
   unsigned t=(unsigned char)s[i++];
   if((t&192)!=128)return false;
   c=c*64+(t&63);
  }
  if(!c||(n==2&&c<2048)||(n==3&&c<65536)||c>0x10ffff||(c>=0xd800&&c<=0xdfff))return false;
  if(c>=0xff01&&c<=0xff5e)c-=0xfee0;
  if(c>=0xff61&&c<=0xff9f)c=half[c-0xff61];
  if(c>=U'ぁ'&&c<=U'ゖ')c+=96;
  if((c==0x3099||c==0x309a)&&!out.empty()){
   auto& p=out.back();
   if(contains(U"ハヒフヘホ",p))p+=c==0x3099?1:2;
   else if(c==0x3099&&contains(U"カキクケコサシスセソタチツテト",p))++p;
   else if(c==0x3099&&p==U'ウ')p=U'ヴ';
   else return false;
  }else out+=c;
 }
 return true;
}
const char* digits[]={"ゼロ","イチ","ニ","サン","ヨン","ゴ","ロク","ナナ","ハチ","キュウ"};
string number(const Text& s){
 string r;
 if(s.size()>12||s.front()=='0'){
  for(auto c:s)r+=digits[c-'0'];
  return r;
 }
 for(int g=int(s.size()-1)/4;g>=0;--g){
  string block;
  for(int j=3;j>=0;--j){
   int i=int(s.size())-4*g-j-1;
   if(i<0)continue;
   int d=s[i]-'0';
   if(!d)continue;
   if(j==3&&(d==3||d==8))block+=d==3?"サンゼン":"ハッセン";
   else if(j==2&&(d==3||d==6||d==8))block+=d==3?"サンビャク":d==6?"ロッピャク":"ハッピャク";
   else{
    if(!j||d!=1)block+=digits[d];
    block+=j==3?"セン":j==2?"ヒャク":j==1?"ジュウ":"";
   }
  }
  if(!block.empty())r+=block+(g==2?"オク":g==1?"マン":"");
 }
 return r;
}
const char* lookup(const Word* a,size_t n,const string& w){
 for(size_t i=0;i<n;i++)if(w==a[i].key)return a[i].value;
 return nullptr;
}
string english(string w,bool unit){
 static const Word units[]={{"V","ボルト"},{"mV","ミリボルト"},{"A","アンペア"},{"mA","ミリアンペア"},{"W","ワット"},{"kW","キロワット"},{"Hz","ヘルツ"},{"kHz","キロヘルツ"},{"MHz","メガヘルツ"},{"GHz","ギガヘルツ"},{"mm","ミリメートル"},{"cm","センチメートル"},{"m","メートル"},{"km","キロメートル"},{"kg","キログラム"},{"g","グラム"},{"GB","ギガバイト"},{"MB","メガバイト"},{"ms","ミリビョウ"}};
 if(unit)if(auto p=lookup(units,sizeof units/sizeof *units,w))return p;
 static const Word extra[]={{"hello","ハロー"},{"world","ワールド"},{"wifi","ワイファイ"},{"bluetooth","ブルートゥース"},{"koyori","コヨリ"},{"nano","ナノ"},{"openai","オープンエーアイ"},{"chatgpt","チャットジーピーティー"},{"python","パイソン"},{"test","テスト"},{"computer","コンピューター"},{"thank","サンク"},{"you","ユー"},{"apple","アップル"},{"google","グーグル"},{"arduino","アルドゥイーノ"},{"windows","ウィンドウズ"},{"audio","オーディオ"},{"speaker","スピーカー"},{"music","ミュージック"},{"good","グッド"},{"morning","モーニング"},{"english","イングリッシュ"}};
 string lower=w;
 for(auto& c:lower)c=char(std::tolower(c));
 if(auto p=lookup(extra,sizeof extra/sizeof *extra,lower))return p;
 auto find=[](const string& key)->const char*{
  auto end=dictWords+sizeof dictWords/sizeof *dictWords;
  auto it=std::lower_bound(dictWords,end,key,[](const Word& e,const string& k){return k.compare(e.key)>0;});
  return it!=end&&key==it->key?it->value:nullptr;
 };
 if(w!="USB"&&w!="ESP"&&w!="AI"){
  if(auto p=find(w))return p;
  if(w.size()>2)if(auto p=find(lower))return p;
 }
 string r;
 for(auto c:lower)r+=letters[c-'a'];
 return r;
}
bool normalize(const Text& s,string& r,string& err,bool* literal){
 static const Word symbols[]={{"+","プラス"},{"-","マイナス"},{"−","マイナス"},{"×","カケル"},{"*","カケル"},{"÷","ワル"},{"=","イコール"},{"%","パーセント"},{"#","シャープ"},{"&","アンド"},{"@","アットマーク"},{"/","スラッシュ"},{"°","ド"},{"℃","ド"},{"Ω","オーム"},{"<","ショウナリ"},{">","ダイナリ"},{"$","ドル"},{"¥","エン"},{"_","アンダーバー"}};
 for(size_t i=0;i<s.size();){
  char32_t c=s[i],next=s[i+1],prev=i?s[i-1]:0;
  if(digit(c)){
   size_t j=i;
   while(digit(s[i]))++i;
   Text whole=s.substr(j,i-j);
   if(i-j<=3)while(s[i]==','&&i+4<=s.size()&&digit(s[i+1])&&digit(s[i+2])&&digit(s[i+3])&&!digit(s[i+4])){
    whole+=s.substr(i+1,3);i+=4;
   }
   r+=number(whole);
   if(s[i]=='.'&&digit(s[i+1])){
    r+="テン";++i;
    while(digit(s[i]))r+=digits[s[i++]-'0'];
   }
   continue;
  }
  if(alpha(c)){
   string w;
   while(alpha(s[i]))w+=char(s[i++]);
   if((w=="Wi"||w=="wi"||w=="WI")&&s[i]=='-'&&(s.substr(i+1,2)==U"Fi"||s.substr(i+1,2)==U"fi"||s.substr(i+1,2)==U"FI")){
    w="wifi";i+=3;
   }
   if((w=="Thank"||w=="thank")&&s.substr(i,4)==U" you"&&!alpha(s[i+4])){
    r+="サンキュー";i+=4;
   }else r+=english(w,digit(prev)||(prev==' '&&i>=w.size()+2&&digit(s[i-w.size()-2])));
   continue;
  }
  ++i;
  if(c>=U'ァ'&&c<=U'ヶ'){
   // Each normalized kana or punctuation mark occupies three UTF-8 bytes.
   if(r.size()/3<cap*2)literal[r.size()/3]=true;
   r+=utf(c);
  }
  else if(contains(U"ー~〜",c))r+="ー";
  else if(c=='?')r+="？";
  else if(contains(U" \t\r\n　",c)){if(!(alpha(prev)&&alpha(next))&&!(digit(prev)&&alpha(next)))r+="、";}
  else if(contains(U"、。,.!:;・…「」『』()[]【】\"'“”",c))r+="、";
  else if(c=='-'&&alpha(prev)&&(alpha(next)||digit(next)))continue;
  else if(auto p=lookup(symbols,sizeof symbols/sizeof *symbols,utf(c)))r+=p;
  else{err="unsupported "+utf(c);return false;}
 }
 return true;
}
// Experiment 94: symmetric int8 tensors, each prefixed by a float scale.
struct Tensor {
 float scale;
 const int8_t* data;
 Tensor(const unsigned char*& p,int n){
  memcpy(&scale,p,4);data=(const int8_t*)(p+4);p+=4+n;
 }
 float operator[](int i)const{return data[i]*scale;}
};
static_assert(sizeof(moras)/sizeof *moras==143);
static_assert(sizeof weights==143*C+4*(3*C*C+C)+4*C+4+11*4);
using Row=float[C];
void predict(const int* ids,int n,float z[][4],Row* x,Row* y){
 auto p=weights;
 Tensor emb(p,143*C);
 for(int i=0;i<n;i++)for(int k=0;k<C;k++)x[i][k]=emb[ids[i]*C+k];
 for(int dilation:{1,2,4,1}){
  Tensor w(p,3*C*C),b(p,C);
  for(int i=0;i<n;i++){
   float sum=0,var=0;
   for(int k=0;k<C;k++){
    float v=b[k];
    for(int t=0;t<3;t++){
     int j=i+(t-1)*dilation;
     if(j<0||j>=n)continue;
     for(int a=0;a<C;a++)v+=x[j][a]*w[(k*C+a)*3+t];
    }
    sum+=(y[i][k]=x[i][k]+std::max(0.f,v));
   }
   sum/=C;
   for(float& v:y[i]){v-=sum;var+=v*v;}
   float inv=1.f/std::sqrt(var/C+1e-5f);
   for(float& v:y[i])v*=inv;
  }
  std::swap(x,y);
 }
 Tensor w(p,4*C),b(p,4);
 for(int i=0;i<n;i++)for(int k=0;k<4;k++){
  z[i][k]=b[k];
  for(int a=0;a<C;a++)z[i][k]+=w[k*C+a]*x[i][a];
 }
}
int mora(const Text& s,size_t pos,int len){
 for(int i=1;i<143;i++)if(s.compare(pos,len,moras[i].key)==0&&moras[i].key[len-1])return i;
 return 0;
}

// A tagged span is one accent phrase. Store boundaries in normalized kana
// positions until digraphs have been folded into moras.
struct Marks {
 bool boundary[2*cap+1]{};
 int16_t nucleus[2*cap+1]{}; // 0 outside, -1 automatic, -2 final, otherwise 1-based
};
bool parseMarks(const Text& s,string& kana,string& err,bool* literal,Marks& marks){
 for(size_t i=0;i<s.size();){
  size_t open=s.find(U'{',i);
  if(!normalize(s.substr(i,open-i),kana,err,literal))return false;
  if(open==Text::npos)break;
  size_t close=s.find(U'}',open+1),colon=s.find(U':',open+1);
  if(close==Text::npos||colon>=close||colon==open+1||colon+1==close){
   err="expected {text:1} or {text:auto}";return false;
  }
  Text value=s.substr(colon+1,close-colon-1);
  int k=-1;
  if(value!=U"auto"){
   k=0;
   for(auto c:value){
    if(!digit(c)||k*10+int(c-'0')>cap){err="invalid accent";return false;}
    k=k*10+int(c-'0');
   }
   if(!k)k=-2;
  }
  size_t a=kana.size()/3;
  if(!normalize(s.substr(open+1,colon-open-1),kana,err,literal))return false;
  size_t b=kana.size()/3;
  if(b>2*cap){err="too long";return false;}
  if(a==b||kana.find("、",a*3)!=string::npos||kana.find("？",a*3)!=string::npos){
   err="keep pauses and punctuation outside accent braces";return false;
  }
  marks.boundary[a]=marks.boundary[b]=true;
  for(size_t j=a;j<b;j++)marks.nucleus[j]=k;
  i=close+1;
 }
 return true;
}
} // namespace

int convert(const string& text,float* out,string& kana,string& seq,string& err,string* accent){
 if(accent)accent->clear();
 kana.clear();seq.clear();err.clear();
 auto fail=[&](const string& reason){err=reason;return 0;};
 if(text.size()>1024)return fail("text exceeds 1024 bytes");
 Text s;
 if(!decode(text,s))return fail("invalid UTF-8 or voicing mark");
 bool literal[cap*2]={},canFix[cap]={};
 Marks marks;
 if(!parseMarks(s,kana,err,literal,marks))return 0;
 if(kana.size()>6*cap)return fail("too long");
 s.clear();
 for(const char* phrase:{"コンニチハ","コンバンハ"}){
  size_t pos=0;
  while((pos=kana.find(phrase,pos))!=string::npos){
   pos+=strlen(phrase);
   kana.replace(pos-3,3,"ワ");
  }
 }
 if(!decode(kana,s))return fail("invalid dictionary");
 int ids[cap],n=0,forced[cap]={};
 bool cut[cap]={};
 for(size_t i=0;i<s.size();){
  if(s[i]==U'、'||s[i]=='?'){
   int mark=s[i++]=='?'?2:1;
   if(!n)continue;
   if(ids[n-1]<=2){ids[n-1]=std::max(mark,ids[n-1]);continue;}
   if(n>=cap)return fail("too long");
   ids[n++]=mark;continue;
  }
  size_t offset=i;
  int id=i+1<s.size()?mora(s,i,2):0;
  if(id&&marks.boundary[i+1])return fail("accent splits a mora");
  if(id)i+=2;
  else{
   auto pos=Text(U"ァィゥェォャュョヮヵヶヰヱ").find(s[i]);
   if(pos!=Text::npos)s[i]=U"アイウエオヤユヨワカケイエ"[pos];
   id=mora(s,i,1);
   if(!id)return fail("unsupported mora "+utf(s[i]));
   ++i;
  }
  if(n>=cap)return fail("too long");
  forced[n]=marks.nucleus[offset];
  cut[n]=marks.boundary[i];
  canFix[n]=offset<cap*2&&literal[offset];
  ids[n++]=id;
 }
 if(n&&ids[n-1]==1)--n;
 if(!n)return fail("no speech");
 int count=2;
 for(int i=0;i<n;i++)count+=ids[i]==2&&i==n-1?0:1+int(*moras[ids[i]].c!=0);
 if(count>cap)return fail("exceeds 112 phones");
 float z[cap][4];
 std::unique_ptr<Row[]> scratch(new(std::nothrow) Row[2*n]);
 if(!scratch)return fail("accent memory");
 predict(ids,n,z,scratch.get(),scratch.get()+n);
 int m=0;
 bool question=false;
 auto emit=[&](const char* phone){
  int id=0;
  while(id<37&&strcmp(phones[id],phone))++id;
  if(m)seq+=' ';
  seq+=phone;
  float* r=out+18*m++;
  std::fill(r,r+18,0.f);r[0]=float(id);
  return r;
 };
 for(int start=0;start<n;){
  if(accent&&start)*accent+=ids[start-1]==2?"？":"、";
  emit("_");
  int end=start;
  while(end<n&&ids[end]>2)++end;
  bool ask=end<n&&ids[end]==2;
  question|=ask;
  // Use the flat (:0) contour for an isolated greeting. Respect tagged spans.
  if(end-start==5 && std::all_of(forced+start,forced+end,[](int k){return k==0;})){
   Text phrase;
   for(int i=start;i<end;i++)phrase+=moras[ids[i]].key;
   if(phrase==U"コンニチワ")std::fill(forced+start,forced+end,-2);
  }
  int ends[cap],groups=0;
  for(int i=start;i<end;i++)if(cut[i]||(!forced[i]&&z[i][1]>0)||i+1==end)ends[groups++]=i+1;
  char prev=0;
  for(int g=0;g<groups;g++){
   int left=g?ends[g-1]:start,right=ends[g],peak=left;
   for(int i=left+1;i<right;i++)if(z[i][0]>z[peak][0])peak=i;
   if(forced[left]>right-left)return fail("accent exceeds "+std::to_string(right-left)+" moras");
   if(forced[left]>0)peak=left+forced[left]-1;
   if(forced[left]==-2)peak=right-1;
   if(accent&&g)*accent+="|";
   for(int i=left;i<right;i++){
    if(accent){
     for(auto p=moras[ids[i]].key;*p;p++)*accent+=utf(*p);
     if(i==peak)*accent+="↓";
    }
    auto a=moras[ids[i]];
    char v=*a.v;
    if(v=='-'){
     if(!prev||!strchr("aiueo",prev))return fail("long mark needs a vowel");
     v=prev;
    }
    if(canFix[i]&&z[i][2]>0){
     Text key=a.key;
     if(key==U"ハ")a.c="w";
     if(key==U"ヘ")a.c="";
     if((key==U"ウ"&&prev=='o')||(key==U"イ"&&prev=='e'))v=prev;
    }
    prev=v;
    if(z[i][3]>0&&(v=='i'||v=='u'))v=char(std::toupper(v));
    char vowel[]={v,0};
    for(const char* p:{a.c,static_cast<const char*>(vowel)})if(*p){
     float* r=emit(p);
     r[10]=i-peak;r[11]=i-left+1;r[12]=right-i;r[13]=right-left;
     r[14]=peak-left+1;r[15]=ask&&g+1==groups;r[16]=g+1;r[17]=groups-g;
    }
   }
  }
  start=end+1;
 }
 if(accent&&ids[n-1]==2)*accent+="？";
 emit("_");
 for(int i=0;i<m;i++){
  int l=i-1,r=i+1;
  while(l>=0&&out[l*18]!=3)--l;
  while(r<m&&out[r*18]!=3)++r;
  float* a=out+i*18;
  a[1]=i;a[2]=m-i;a[3]=float(i)/m;a[4]=i-l;a[5]=r-i;
  a[6]=float(i-l)/(r-l);a[7]=l>0;a[8]=r<m-1;a[9]=question;
  for(int k=1;k<18;k++)a[k]=std::clamp((a[k]-meanX[k-1])/stdX[k-1],-4.f,4.f);
 }
 return m;
}
}
