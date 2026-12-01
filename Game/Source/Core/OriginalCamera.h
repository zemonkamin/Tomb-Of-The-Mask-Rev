#pragma once
#include <cmath>
namespace Tomb {
inline float OriginalOrthographicSize(float width,float height) {
    if(width<=0||height<=0)return 1.42f;
    const float aspect=width/height;
    const int rounded=int(std::floor(aspect*100+.5f));
    // CanvasSizeController.Awake, VA 0x29db54.
    return rounded==75?1.34f:rounded<=55?.8f/aspect:1.42f;
}
}
