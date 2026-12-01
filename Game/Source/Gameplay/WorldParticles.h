#pragma once
#include <vector>
#include <algorithm>
#include <cmath>
#include "Gameplay/OriginalWorldParticles.h"
namespace Tomb {
struct WorldParticle {
    float x=0,y=0,vx=0,vy=0,ax=0,ay=0,size=0,rotation=0,age=0;
    unsigned kind=0;
    bool frozen=false;
};
struct WorldEmitter {float x,y,rotation,scale,age=0;unsigned kind,emitted=0;bool frozen;};
class WorldParticles {
public:
    std::vector<WorldParticle> particles;
    std::vector<WorldEmitter> emitters;
    void Reset(){particles.clear();emitters.clear();random=0x47f71U;}
    void Start(unsigned kind,float x,float y,float rotation,float scale,bool frozen) {
        if(kind>1||emitters.size()>=128)return;
        WorldEmitter e;e.kind=kind;e.x=x;e.y=y;e.rotation=rotation;e.scale=scale;e.frozen=frozen;emitters.push_back(e);
    }
    void Emit(unsigned kind,float x,float y,float rotation=0,float scale=1,bool frozen=false,float initialAge=0) {
        if(kind>2||particles.size()>=2048)return;
        const auto& c=OriginalWorldParticles::Configs[kind];
        const float radians=rotation*.0174532925199433f,cosine=std::cos(radians),sine=std::sin(radians);
        auto transform=[&](float& px,float& py){const float old=px*scale;px=cosine*old-sine*py;py=sine*old+cosine*py;};
        WorldParticle p;p.kind=kind;p.frozen=frozen;
        float ox=(Unit()-.5f)*c.shape[0],oy=(Unit()-.5f)*c.shape[1];transform(ox,oy);
        p.x=x+ox/.12f;p.y=y-oy/.12f;
        // Shape randomDirectionAmount=1: random unit sphere, projected onto XY.
        const float z=Unit()*2-1,angle=Unit()*6.283185307179586f,radial=std::sqrt(std::max(0.0f,1-z*z));
        float vx=c.speed*radial*std::cos(angle)+Between(c.velocity[0]);
        float vy=c.speed*radial*std::sin(angle)+Between(c.velocity[1]);transform(vx,vy);
        float ax=c.force[0],ay=c.force[1];transform(ax,ay);ay-=9.81f*c.gravity;
        p.vx=vx/.12f;p.vy=-vy/.12f;p.ax=ax/.12f;p.ay=-ay/.12f;
        p.size=Between(c.size);p.rotation=rotation+Between(c.rotation)*57.295779513f;
        Advance(p,initialAge);particles.push_back(p);
    }
    void Tick(float dt) {
        if(!std::isfinite(dt)||dt<=0)return;
        for(auto& p:particles)Advance(p,dt);
        particles.erase(std::remove_if(particles.begin(),particles.end(),[](const WorldParticle& p){return p.age+.000001f>=OriginalWorldParticles::Configs[p.kind].lifetime;}),particles.end());
        for(auto& e:emitters) {
            e.age+=dt;const auto& c=OriginalWorldParticles::Configs[e.kind];
            const unsigned count=std::min(c.maximum,unsigned((std::min(e.age,c.duration)+.000001f)*c.rate));
            while(e.emitted<count){++e.emitted;Emit(e.kind,e.x,e.y,e.rotation,e.scale,e.frozen,std::max(0.0f,e.age-e.emitted/c.rate));}
        }
        emitters.erase(std::remove_if(emitters.begin(),emitters.end(),[](const WorldEmitter& e){return e.age+.000001f>=OriginalWorldParticles::Configs[e.kind].duration;}),emitters.end());
    }
    void Translate(float dx,float dy){for(auto& p:particles){p.x+=dx;p.y+=dy;}for(auto& e:emitters){e.x+=dx;e.y+=dy;}}
    void Trim(float left,float right,float bottom) {
        particles.erase(std::remove_if(particles.begin(),particles.end(),[&](const WorldParticle& p){return p.x<left||p.x>right||p.y>=bottom;}),particles.end());
        emitters.erase(std::remove_if(emitters.begin(),emitters.end(),[&](const WorldEmitter& e){return e.x<left||e.x>right||e.y>=bottom;}),emitters.end());
    }
    static void Color(const WorldParticle& p,float* rgba) {
        const auto& c=OriginalWorldParticles::Configs[p.kind];const float t=std::min(1.0f,p.age/c.lifetime);
        for(unsigned n=0;n<4;++n)rgba[n]=c.start[n]+(c.end[n]-c.start[n])*t;
        if(p.kind==2){rgba[0]=1;rgba[1]=246.0f/255;rgba[2]=0;}
        if(p.frozen){rgba[0]=rgba[1]=rgba[2]=186.0f/255;}
    }
private:
    unsigned random=0x47f71U;
    float Unit(){random^=random<<13;random^=random>>17;random^=random<<5;return (random&0xffffff)/16777216.0f;}
    float Between(const float* pair){return pair[0]+(pair[1]-pair[0])*Unit();}
    static void Advance(WorldParticle& p,float dt){p.x+=p.vx*dt+.5f*p.ax*dt*dt;p.y+=p.vy*dt+.5f*p.ay*dt*dt;p.vx+=p.ax*dt;p.vy+=p.ay*dt;p.age+=dt;}
};
}
