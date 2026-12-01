#pragma once
#include <algorithm>
#include <cmath>
// Generated from original BlinkGreenYellow RGBA streamed cubic curves.
namespace Tomb { namespace OriginalMissionBlink {
struct Key {float time;unsigned channel;float a,b,c,d;};
static const float Duration=0.333333343f;
static const Key Keys[]={{0.000000000f,0,431.999938965f,-107.999984741f,0.000000000f,1.000000000f},{0.000000000f,1,-15.247056007f,3.811764002f,0.000000000f,0.964705884f},{0.000000000f,2,-355.764678955f,88.941169739f,0.000000000f,0.000000000f},{0.166666672f,0,-431.999938965f,107.999984741f,0.000000000f,0.000000000f},{0.166666672f,1,15.247056007f,-3.811764002f,0.000000000f,1.000000000f},{0.166666672f,2,355.764678955f,-88.941169739f,0.000000000f,0.823529422f},{0.333333343f,0,0.000000000f,0.000000000f,0.000000000f,1.000000000f},{0.333333343f,1,0.000000000f,0.000000000f,0.000000000f,0.964705884f},{0.333333343f,2,0.000000000f,0.000000000f,0.000000000f,0.000000000f}};
inline void Color(float time,float* rgba) {
time=std::fmod(std::max(0.0f,time),Duration);rgba[0]=1;rgba[1]=246.0f/255;rgba[2]=0;rgba[3]=1;
for(const auto& key:Keys)if(key.time<=time){const float t=time-key.time;rgba[key.channel]=std::max(0.0f,std::min(1.0f,((key.a*t+key.b)*t+key.c)*t+key.d));}
}
} }
