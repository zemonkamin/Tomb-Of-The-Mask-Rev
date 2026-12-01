#pragma once
#include <vector>
#include <cmath>
namespace Tomb {
struct RotorTile { int index=0; unsigned char type=0; RotorTile(int at,unsigned char t):index(at),type(t){} };
struct Rotor {
    int x=0,y=0,direction=1,turns=0;
    float progress=0;
    bool rotating=false;
    std::vector<RotorTile> tiles;
    float Angle() const { return rotating?direction*90*progress:0; }
    void Transform(float px,float py,float& ox,float& oy,float degrees) const {
        const float a=degrees*.0174532925199433f,c=std::cos(a),s=std::sin(a);
        px-=x;py-=y;ox=x+px*c-py*s;oy=y+px*s+py*c;
    }
};
}
