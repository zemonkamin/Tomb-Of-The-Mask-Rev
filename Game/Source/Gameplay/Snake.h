#pragma once
#include <vector>
namespace Tomb {
struct SnakeLine {
    int originX=0,originY=0,dx=0,dy=0;
    std::vector<unsigned char> gaps;
};
struct Snake {
    int originX=0,originY=0,dx=0,dy=0,trigger=-1;
    std::vector<unsigned char> gaps;
    bool active=false,alive=true;
    float delay=1,path=0,animation=0,volume=.1f;
    int frame=0;
    unsigned effectId=0;
    std::vector<SnakeLine> following;
    unsigned nextLine=0;
    float particleTimeout=0;
    std::vector<unsigned char> particleEdges;
    bool Dangerous(size_t offset) const {
        return alive&&active&&delay<=0&&gaps[offset]&&path>=offset+.5f&&path-23<offset+.5f;
    }
};
}
