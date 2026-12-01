#pragma once
namespace Tomb {
struct Monkey {
    float x=0,y=0,offset=1.6f,delay=0,wait=1.5f,attack=1,animation=0,bob=0;
    int phase=0,bobDirection=-1;
    bool alive=true;
};
struct Rock { float x=0,y=0,speed=.36f; bool alive=true,collidable=true; };
}
