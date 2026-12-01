#pragma once
namespace Tomb {
enum class ActorKind { Bat, Cannon, Bullet, Fish };
struct Actor {
    ActorKind kind=ActorKind::Bat;
    float x=0,y=0,delay=0,animationTime=0;
    int dx=0,dy=0;
    bool alive=true;
    bool playerContact=false;
    int frame=0;
    float spriteTimer=.1f;
    bool attacking=false;
    int rotor=-1;
    float rotorX=0,rotorY=0,rotation=0;
};
inline bool ActorDirection(unsigned char tile,ActorKind& kind,int& dx,int& dy) {
    dx=dy=0;
    switch(tile) {
    case 76:kind=ActorKind::Bat;dx=1;break;
    case 77:kind=ActorKind::Bat;dx=-1;break;
    case 88:kind=ActorKind::Bat;dy=-1;break;
    case 89:kind=ActorKind::Bat;dy=1;break;
    case 74:kind=ActorKind::Cannon;dx=1;break;
    case 73:kind=ActorKind::Cannon;dx=-1;break;
    case 85:kind=ActorKind::Cannon;dy=-1;break;
    case 97:kind=ActorKind::Cannon;dy=1;break;
    case 102:kind=ActorKind::Fish;break;
    default:return false;
    }
    return true;
}
}
