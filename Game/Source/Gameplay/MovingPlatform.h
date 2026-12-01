#pragma once
#include <vector>
namespace Tomb {
struct PlatformBrick { int x=0,y=0; PlatformBrick(int px,int py):x(px),y(py){} };
struct MovingPlatform {
    float x=0,y=0,delay=0,animation=0;
    int dx=0,dy=0,frame=0;
    std::vector<PlatformBrick> bricks;
};
inline bool IsPlatformTile(unsigned char t){return t==78||t==79||t==90||t==91;}
}
