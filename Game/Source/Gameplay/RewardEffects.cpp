#include "Gameplay/RewardEffects.h"
#include "Gameplay/OriginalRewardEffects.h"
#include "Rendering/OriginalLevelPopup.h"
#include <algorithm>
#include <cmath>
namespace Tomb {
unsigned RewardEffects::Random(unsigned range) {
    random^=random<<13;random^=random>>17;random^=random<<5;
    return range?random%range:0;
}
void RewardEffects::Reset(){active=false;box=unlockPlayed=levelEmitter=false;elapsed=accumulator=0;timeout=OriginalRewardEffects::EmissionInterval;stars.clear();}
void RewardEffects::Start(bool openBox,unsigned seed,float openingDelay) {
    Reset();active=true;box=openBox;random=seed?seed:1;unlockDelay=openingDelay;
    for(int n=0;n<20;++n)Emit();
}
void RewardEffects::StartLevel(unsigned seed) {
    Reset();active=levelEmitter=true;random=seed?seed:1;timeout=OriginalLevelPopup::StarInterval;
    for(int n=0;n<20;++n)Emit();
}
void RewardEffects::Emit() {
    float x=0,y=0;const auto* hole=levelEmitter?OriginalLevelPopup::StarHole:OriginalRewardEffects::Hole;
    // StarPosition samples integer quarter-size coordinates, doubles them,
    // and tries at most 20 candidates to avoid the serialized hole rectangle.
    for(int attempt=0;attempt<20;++attempt) {
        x=(int(Random(levelEmitter?107:81))-(levelEmitter?53:40))*2.0f;
        y=(int(Random(levelEmitter?143:81))-(levelEmitter?71:40))*2.0f;
        if(x<hole[0]||x>hole[0]+hole[2]||y<hole[1]||y>hole[1]+hole[3])break;
    }
    stars.push_back(RewardStar(x,y,levelEmitter?OriginalLevelPopup::StarWeights[Random(5)]:OriginalRewardEffects::Weights[Random(6)]));
}
int RewardEffects::UnlockFrame() const {
    if(!active||!box||elapsed+.000001f<unlockDelay)return -1;
    const auto& clip=OriginalRewardEffects::Clips[3];
    const int frame=int(std::max(0.0f,elapsed-unlockDelay+.000001f)*clip.rate);
    return frame<int(clip.count)?frame:-1;
}
bool RewardEffects::Tick(float dt) {
    if(!active||!std::isfinite(dt)||dt<=0)return false;
    accumulator+=std::min(dt,1.0f);bool sound=false;
    const float step=1.0f/60;
    while(accumulator+.0000001f>=step) {
        accumulator=std::max(0.0f,accumulator-step);elapsed+=step;
        for(auto& star:stars)star.age+=step;
        stars.erase(std::remove_if(stars.begin(),stars.end(),[](const RewardStar& star){
            const auto& clip=OriginalRewardEffects::Clips[star.kind];return star.age+.000001f>=clip.count/clip.rate;
        }),stars.end());
        timeout-=step;
        if(timeout<=.000001f){timeout+=levelEmitter?OriginalLevelPopup::StarInterval:OriginalRewardEffects::EmissionInterval;Emit();}
        if(box&&!unlockPlayed&&elapsed+.000001f>=unlockDelay){unlockPlayed=true;sound=true;}
    }
    return sound;
}
}
