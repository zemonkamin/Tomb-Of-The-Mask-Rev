#pragma once
#include <vector>
#include <cstddef>
namespace Tomb {
struct RoutePoint { float x=0,y=0; RoutePoint(float px,float py):x(px),y(py){} };
struct LightBall {
    float x=0,y=0,initialX=0,initialY=0;
    int trigger=-1;
    bool active=false,alive=true;
    bool playerContact=false;
    float cooldown=.3f,speed=0,animation=0;
    std::vector<RoutePoint> route;
    size_t checkpoint=0;
};
}
