#pragma once
#include <algorithm>
#include <cmath>
namespace Tomb {
// Horizontal ScrollRect: serialized inertia=0.135 and elasticity=0.1.
class ScrollMotion {
public:
    void Begin(float offset,float minimum,float maximum,float viewport) {
        low=minimum;high=maximum;view=std::max(1.0f,viewport);
        position=previous=start=offset;velocity=0;dragging=active=true;
    }
    void Drag(float delta) {
        if(!dragging||!std::isfinite(delta))return;
        const float desired=start+delta,edge=Clamp(desired),excess=desired-edge;
        const float rubber=view*(1-1/(1+std::abs(excess)*.55f/view));
        position=edge+(excess<0?-rubber:rubber);
    }
    void End(){dragging=false;}
    void Cancel(){dragging=active=false;velocity=0;}
    void Tick(float dt) {
        if(!active||!std::isfinite(dt)||dt<=0)return;
        if(dragging) {
            const float sample=(position-previous)/dt;
            velocity+=(sample-velocity)*std::min(1.0f,dt*10);
        } else {
            const float target=Clamp(position),error=position-target;
            if(std::abs(error)>.0001f) {
                const float omega=20,x=omega*dt;
                const float decay=1/(1+x+.48f*x*x+.235f*x*x*x);
                const float impulse=(velocity+omega*error)*dt;
                const float next=target+(error+impulse)*decay;
                velocity=(velocity-omega*impulse)*decay;
                position=(target-position>0)==(next>target)?target:next;
                if(position==target)velocity=0;
                if(std::abs(position-target)<.001f&&std::abs(velocity)<1){position=target;velocity=0;}
            } else {
                velocity*=std::pow(.135f,dt);
                if(std::abs(velocity)<1)velocity=0;
                position+=velocity*dt;
            }
            if(velocity==0&&std::abs(position-Clamp(position))<.001f){position=Clamp(position);active=false;}
        }
        previous=position;
    }
    float Position()const{return position;}
    float Velocity()const{return velocity;}
    bool Active()const{return active;}
private:
    float Clamp(float value)const{return std::max(low,std::min(high,value));}
    float position=0,previous=0,start=0,velocity=0,low=0,high=0,view=1;
    bool dragging=false,active=false;
};
}
