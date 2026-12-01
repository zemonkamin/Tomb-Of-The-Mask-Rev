#pragma once
#include <vector>
#include <cstdint>
namespace Tomb {
struct WindParticle {
    // Position relative to the emitter, in world units with Y pointing down.
    float x=0,y=0,length=1,maximum=10,opacity=0;
    float color[3];
    int direction=1,growth=1;
    WindParticle(){for(int i=0;i<3;++i)color[i]=1;}
};
class Wind {
public:
    void Reset(unsigned seed=1);
    void Start(int direction,float width,float originX,float originY);
    void Stop(){active=false;}
    void Tick(float dt,float cameraY,const float color[3]);
    // The emitter is expressed in grid coordinates; children remain local.
    float x=0,y=0,width=1;
    int direction=1;
    bool active=false;
    std::vector<WindParticle> particles;
private:
    float timeout=.05f;
    std::uint32_t random=1;
    float Random();
};
}
