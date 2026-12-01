#pragma once
#include <algorithm>
#include <cmath>
namespace Tomb {
// RouletteController.Update / FixedUpdate / AnimateSector (ARMv7).
struct RouletteMotion {
    static int Sector(float rotation) {
        float euler=std::fmod(-rotation,360.0f);if(euler<0)euler+=360;
        float angle=(360-euler)+1;if(angle<359)angle+=1;
        const int sector=int(angle)/45;return sector<8?sector:0;
    }
    static bool Step(float dt,float& rotation,float& speed,float& delay,float& arrow,bool& tag,bool& pip) {
        pip=false;
        if(delay>0)delay-=dt;
        if(delay<=0)speed*=std::pow(.98f,dt*60);
        rotation+=dt*speed*-60;
        if(rotation< -360)rotation+=360;else if(rotation>=360)rotation-=360;
        float phase=-rotation;
        if(rotation< -45)do{phase-=45;}while(phase>45);
        if(phase>8||phase<0) {
            arrow=std::max(0.0f,arrow-600*dt);
            if(tag){pip=true;tag=false;}
        } else {arrow=phase*5;if(speed>0)tag=true;}
        if(std::abs(speed)>=.1f)return false;
        if(tag){tag=false;speed=(arrow/40+1)*-.15f;return false;}
        return true;
    }
    static int Predict(float hold,float* finalRotation=nullptr) {
        float rotation=0,speed=13,delay=hold,arrow=0;bool tag=false,pip=false;
        for(int tick=0;tick<1200;++tick)if(Step(1.0f/60,rotation,speed,delay,arrow,tag,pip)) {
            if(finalRotation)*finalRotation=rotation;return Sector(rotation);
        }
        return -1;
    }
    // Earlier Windows saves stored a forced sector. Preserve that pending
    // entitlement by finding a natural stop, without teleporting the wheel.
    static float MigrateHold(int sector,float previous) {
        float best=previous,distance=100;
        for(int i=0;i<=96;++i) {
            const float hold=1.48f+i*.005f;
            if(Predict(hold)!=sector)continue;
            if(std::abs(hold-previous)<distance){best=hold;distance=std::abs(hold-previous);}
        }
        return best;
    }
};
}
