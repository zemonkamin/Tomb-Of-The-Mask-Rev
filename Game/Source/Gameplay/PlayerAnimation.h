#pragma once
#include <vector>
namespace Tomb {
// Original PlayerState values, separate from the screen/attempt state.
enum class PlayerPose { Undefined=0,Arrive=1,Idle=2,Jump=3,LongJump=4,Run=5 };
class PlayerAnimation {
public:
    PlayerAnimation();
    void Reset();
    void Change(PlayerPose value);
    void Tick(float dt);
    void Launch(int dx,int dy);
    void Land();
    void SetRunning(bool value);
    void Reveal();
    void Blink(float r,float g,float b);
    bool Blinking() const {return blinking;}
    float color[3];
    const wchar_t* Sprite(int mask) const;
    unsigned FrameCount() const;
    PlayerPose pose=PlayerPose::Arrive;
    unsigned frame=0;
    float rotation=0,scaleX=1,opacity=1; // rotation is Unity Z, Y points up.
    bool visible=true;
private:
    bool running=false;
    unsigned nextFrame=0;
    float interval=.1f,timeout=.1f,rate=10,fadeRemaining=0;
    bool blinking=false;
    unsigned blinkPhase=0;
    float blinkRemaining=0,blinkTarget[3],blinkDelta[3];
    void TickBlink(float dt);
};
enum class PlayerEffectKind { Jump,Landing,Death,Save,Portal,Exit,DotPick,CoinPick,IceDestroy,BulletBang,PowerupPick,CannonShot,PowerupGlow };
struct PlayerEffect {
    PlayerEffectKind kind;
    float x,y,rotation,scaleX,age=0;
    bool attached=false;
    bool frozen=false;
    unsigned char sourceTile=0;
    int rotor=-1;
    PlayerEffect(PlayerEffectKind k,float px,float py,float angle=0,float scale=1,bool follow=false)
        :kind(k),x(px),y(py),rotation(angle),scaleX(scale),attached(follow){}
};
struct PlayerTrail {
    float x=0,y=0,rotation=0,scaleX=1,length=0,maximum=.5f;
    bool attached=true;
};
struct PowerupGlow {float x=0,y=0,remaining=.85f;unsigned char tile=0;};
}
