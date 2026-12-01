#pragma once
namespace Tomb {
struct SpikeTrap {
    float x=0,y=0,remaining=0;
    int dx=0,dy=0,phase=0;
    bool playerContact=false;
    bool Dangerous() const { return phase==2||phase==3; }
    int Frame() const { return phase==3?2:phase==2?1:0; }
};
}
