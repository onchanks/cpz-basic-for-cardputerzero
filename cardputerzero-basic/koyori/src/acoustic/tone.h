// Synthetic coefficients for exercising the inference and playback path.
static const float embweight[96]={},acweight[96*17]={},acbias[96]={};
static const float zeros[288]={},headweightscale[251]={},headbias[251]={};
static const int8_t headweight[251*96]={},basis[269*48]={};
static const float basisscale[269]={},dev[251]={};
static const float center[269]={6,6,6,6,6,6,6,6,6,6,6,6};
static Layer layers[8];
static float avg[251];
static const float toneFeatures[3*18]={};
static const Example examples[7]={{toneFeatures,3},{toneFeatures,3},{toneFeatures,3},
 {toneFeatures,3},{toneFeatures,3},{toneFeatures,3},{toneFeatures,3}};
static void initTone(){
 for(auto &layer:layers)layer={zeros,zeros,headweight,zeros,zeros,zeros,zeros};
 avg[0]=logf(48.f);
 for(int i=0;i<5;i++){
  avg[1+i*50]=logf(375.f);
  avg[2+i*50]=logf(350.f);
 }
}
