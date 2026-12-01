#pragma once
#include <algorithm>
#include <cmath>
namespace Tomb {
// PlayerController's independent coin/dot/ice/tramplin pitch chains.
class GameplayAudio {
public:
    void Reset(){for(auto& chain:chains){chain.pitch=1;chain.remaining=0;}}
    void Tick(float dt) {
        if(!std::isfinite(dt)||dt<=0)return;
        for(auto& chain:chains) {
            if(chain.remaining>0)chain.remaining-=dt;
            if(chain.remaining<=0)chain.pitch=1;
        }
    }
    float Next(unsigned index) {
        if(index>=4)return 1;
        auto& chain=chains[index];chain.pitch+=.02f;chain.remaining=index==3?.3f:.1f;
        return chain.pitch;
    }
    static float Volume(float dx,float dy) {
        dx*=.12f;dy*=.12f;
        return std::max(0.0f,1-(dx*dx+dy*dy)/2.25f);
    }
private:
    struct Chain {float pitch=1,remaining=0;};
    Chain chains[4];
};
}
