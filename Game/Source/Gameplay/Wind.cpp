#include "Gameplay/Wind.h"
#include "Gameplay/GameSession.h"
#include "Gameplay/OriginalWind.h"
#include "Gameplay/OriginalPowerups.h"
#include "Rendering/OriginalVisuals.h"
#include <algorithm>
#include <cmath>
namespace Tomb {
float Wind::Random(){random=random*1664525U+1013904223U;return float(random>>8)/16777216.0f;}
void Wind::Reset(unsigned seed){*this=Wind();random=seed?seed:1;timeout=1/OriginalWind::GenerationRate;}
void Wind::Start(int value,float span,float originX,float originY) {
    direction=value<0?-1:1;width=span;x=originX;y=originY;active=true;
    // Unity deactivates the whole emitter on landing; reactivation keeps the
    // children and generation timeout, rather than starting a new burst.
}
void Wind::Tick(float dt,float cameraY,const float color[3]) {
    if(!active||!std::isfinite(dt)||dt<=0)return;
    for(auto& p:particles) {
        p.length+=dt*p.growth*OriginalWind::ScaleSpeed;
        if(p.length>=p.maximum)p.growth=-1;
        if(p.growth>0)p.opacity=std::min(OriginalWind::MaxOpacity,p.opacity+dt*OriginalWind::FadeInSpeed);
        else p.opacity=std::max(0.0f,p.opacity-dt*OriginalWind::FadeOutSpeed);
        p.y-=dt*OriginalWind::Speed*p.direction;
    }
    particles.erase(std::remove_if(particles.begin(),particles.end(),[&](const WindParticle& p) {
        return (p.growth<0&&p.opacity<=0)||(y-cameraY)*.12f+p.y>OriginalWind::CullDistance;
    }),particles.end());
    timeout-=dt;
    while(timeout<0) {
        WindParticle p;
        p.y=(direction>0?1.0f:-1.0f)*Random()*OriginalWind::SpawnExtent;
        p.x=(Random()*2-1)*width*.5f;
        p.direction=direction;p.maximum=OriginalWind::ScaleMin+Random()*(OriginalWind::ScaleMax-OriginalWind::ScaleMin);
        for(int i=0;i<3;++i)p.color[i]=color[i];
        particles.push_back(p);timeout+=1/OriginalWind::GenerationRate;
    }
}
void GameSession::TickWind(float dt) {
    if(bonusKind==1)bonusEoloAge+=dt;
    if(!wind.active)return;
    if(bonusKind==1) {
        wind.x=cameraX;
        // Native min(cameraWorldY,eoloWorldY+1.42), expressed with Y down.
        wind.y=std::max(cameraY,bonusEoloY-OriginalWind::SpawnExtent/.12f);
    } else {wind.x=cameraX;wind.y=cameraY;}
    const int palette=arcadeMode?ArcadeZone()%13:((stage-1)/5)%13;
    float color[3];for(int i=0;i<3;++i)color[i]=PowerupActive(2)?OriginalPowerups::FreezeColor:OriginalVisuals::MainColors[palette][i];
    wind.Tick(dt,cameraY,color);
}
}
