#pragma once
#include "Gameplay/OriginalWorldColors.h"
#include <algorithm>
#include <cmath>
namespace Tomb {
struct WorldColor {
    float v[4];
    WorldColor(){for(auto& n:v)n=0;}
    explicit WorldColor(const float* source){for(unsigned n=0;n<4;++n)v[n]=source[n];}
    float operator[](unsigned n)const{return v[n];}
};
// GameController.UpdateDot/Wall/Enemy/LavaColor. Phase changes deliberately
// happen after evaluating the old phase, with no carry into the new timeout.
class WorldColors {
public:
    WorldColors(){Reset(0);}
    void Reset(int palette) {
        selected=std::max(0,palette)%13;frozen=false;
        for(unsigned n=0;n<13;++n)order[n]=n;
        for(auto& channel:channels)channel=Channel();
        channels[1].value=WorldColor(OriginalWorldColors::Main[selected]);
    }
    void SetFrozen(bool value,bool restart=false) {
        if(frozen==value&&!restart)return;
        frozen=value;
        for(auto& channel:channels)channel.remaining=0;
    }
    bool Frozen()const{return frozen;}
    unsigned Palette()const{return selected;}
    // Native Range(1, floor(13*.66)) chooses positions 1..7 of the mutable pool.
    void SelectNext(unsigned position) {
        position=std::max(1u,std::min(7u,position));selected=order[position];
        for(unsigned n=position;n<12;++n)order[n]=order[n+1];
        order[12]=selected;
    }
    WorldColor Active()const{return WorldColor(frozen?OriginalWorldColors::Freeze:OriginalWorldColors::Main[selected]);}
    const WorldColor& Dot()const{return channels[0].value;}
    const WorldColor& Wall()const{return channels[1].value;}
    const WorldColor& Spikes()const{return channels[2].value;}
    const WorldColor& Lava()const{return channels[3].value;}
    unsigned Phase(unsigned channel)const{return channels[channel].phase;}
    float Remaining(unsigned channel)const{return channels[channel].remaining;}
    void Tick(float dt) {
        if(!std::isfinite(dt)||dt<=0)return;
        for(unsigned index=0;index<4;++index) {
            auto& channel=channels[index];
            if(channel.remaining>0) {
                channel.remaining=std::max(0.0f,channel.remaining-dt);
                const float t=channel.remaining/OriginalWorldColors::Durations[index][channel.phase];
                const float factor=t<.5f?2*t*t:1-2*(1-t)*(1-t);
                for(unsigned n=0;n<4;++n)channel.value.v[n]=channel.target[n]-channel.delta[n]*factor;
            }
            if(channel.remaining==0) {
                channel.phase=(channel.phase+1)%OriginalWorldColors::Counts[index];
                channel.remaining=OriginalWorldColors::Durations[index][channel.phase];
                const float* target=frozen?OriginalWorldColors::Freeze:OriginalWorldColors::Main[selected];
                if(channel.phase==0)target=index==0?OriginalWorldColors::Yellow:index==1?
                    (frozen?OriginalWorldColors::Freeze:OriginalWorldColors::Sub[selected]):OriginalWorldColors::Green;
                channel.target=WorldColor(target);
                for(unsigned n=0;n<4;++n)channel.delta.v[n]=channel.target[n]-channel.value[n];
            }
        }
    }
private:
    struct Channel {WorldColor value,target,delta;unsigned phase=0;float remaining=0;};
    Channel channels[4];unsigned selected=0,order[13];bool frozen=false;
};
}
