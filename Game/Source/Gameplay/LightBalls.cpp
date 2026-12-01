#include "Gameplay/GameSession.h"
#include "Gameplay/OriginalActors.h"
#include <algorithm>
#include <cmath>

namespace Tomb {
namespace {
float DistanceToSegment(float ax,float ay,float bx,float by,float px,float py) {
    const float dx=bx-ax,dy=by-ay,length=dx*dx+dy*dy;
    const float t=length>0?std::max(0.0f,std::min(1.0f,((px-ax)*dx+(py-ay)*dy)/length)):0;
    const float x=ax+dx*t-px,y=ay+dy*t-py;
    return x*x+y*y;
}
}
void GameSession::InitializeLightBalls() {
    lightBalls.clear();
    int balls[6],triggers[6];
    for(int i=0;i<6;++i)balls[i]=triggers[i]=-1;
    for(int row=height-1;row>=0;--row)for(int column=0;column<width;++column) {
        const int t=Tile(column,row),group=(t-23)/12;
        if(t>=23&&t<=84&&group<6) {
            if((t-23)%12==0)triggers[group]=row*width+column;
            else if((t-24)%12==0)balls[group]=row*width+column;
        }
    }
    for(int group=0;group<6;++group)if(balls[group]>=0&&triggers[group]>=0) {
        LightBall ball;
        ball.x=ball.initialX=float(balls[group]%width);
        ball.y=ball.initialY=float(balls[group]/width);
        ball.trigger=triggers[group];
        lightBalls.push_back(ball);
    }
}
void GameSession::ActivateLightTrigger(int index) {
    for(auto& ball:lightBalls)if(ball.alive&&!ball.active&&ball.trigger==index) {
        ball.active=true;
        ball.route.clear();ball.checkpoint=0;
        ball.route.push_back(RoutePoint(float(index%width),float(index/width)));
        sounds.push_back(L"lightBallStartAudio");
    }
}
void GameSession::SaveLightCheckpoint() {
    CaptureCheckpoint();
    // SavePrevPosition raises DoCheckpointChanged at a normal landing. Remove
    // an unvisited loop before appending the new landing, as AddNewCheckpoint does.
    for(auto& ball:lightBalls)if(ball.active&&ball.alive) {
        for(size_t i=ball.route.size();i>ball.checkpoint;--i) {
            const auto& p=ball.route[i-1];
            if(std::abs(p.x-x)<.01f/.12f&&std::abs(p.y-y)<.01f/.12f) {
                ball.route.erase(ball.route.begin()+i-1,ball.route.end());break;
            }
        }
        ball.route.push_back(RoutePoint(x,y));
    }
}
void GameSession::CheckLightContact(float ax,float ay,float bx,float by) {
    if(state!=State::Playing)return;
    const float radius=(OriginalActors::PlayerRadius+OriginalActors::LightBallRadius)/.12f;
    for(auto& ball:lightBalls)if(ball.alive&&!ball.playerContact&&
        DistanceToSegment(ax,ay,bx,by,ball.x,ball.y)<radius*radius) {
        HitLightBall(ball);return;
    }
}
void GameSession::TickLightBalls() {
    using namespace OriginalActors;
    for(auto& ball:lightBalls) {
        const float contactRadius=(PlayerRadius+LightBallRadius)/.12f;
        if(DistanceToSegment(x,y,x,y,ball.x,ball.y)>=contactRadius*contactRadius)ball.playerContact=false;
        if(!ball.alive||!ball.active)continue;
        if(ball.cooldown>0) {
            ball.cooldown-=FixedStep();
            if(ball.cooldown<=.000001f) {ball.cooldown=0;ball.speed=LightBallSpeed*.5f;}
            continue;
        }
        ball.animation+=FixedStep();
        if(ball.speed>0&&ball.speed<LightBallSpeed)ball.speed=std::min(LightBallSpeed,ball.speed+FixedStep());
        if(ball.checkpoint>=ball.route.size())continue;
        auto target=ball.route[ball.checkpoint];
        float dx=target.x-ball.x,dy=target.y-ball.y;
        float distance=std::sqrt(dx*dx+dy*dy);
        if(distance<.00001f) {
            ball.x=target.x;ball.y=target.y;++ball.checkpoint;
            if(ball.checkpoint>=ball.route.size())continue;
            target=ball.route[ball.checkpoint];dx=target.x-ball.x;dy=target.y-ball.y;
            distance=std::sqrt(dx*dx+dy*dy);
            if(distance<.00001f)continue;
        }
        const float oldX=ball.x,oldY=ball.y;
        const float step=std::min(distance,ball.speed/.12f*FixedStep());
        ball.x+=dx/distance*step;ball.y+=dy/distance*step;
        if(step>=distance-.000001f)++ball.checkpoint;
        // Original layer mask 0x200 hits walls at tileSize - 0.03. Static grid
        // support covers ordinary walls, ice, cannons, fish and active timers.
        const int tx=int(std::round(ball.x)),ty=int(std::round(ball.y));
        for(int cy=ty-1;cy<=ty+1&&ball.alive;++cy)for(int cx=tx-1;cx<=tx+1;++cx) {
            if(!ActorWall(cx,cy))continue;
            const float ox=cx-ball.x,oy=cy-ball.y;
            const float forward=(ox*dx+oy*dy)/distance;
            const float sideways=std::abs(ox*dy-oy*dx)/distance;
            if(forward>=0&&forward<.75f&&sideways<.5f) {
                ball.alive=false;sounds.push_back(L"lightBallStopAudio");break;
            }
        }
        const float radius=(PlayerRadius+LightBallRadius)/.12f;
        if(ball.alive&&state==State::Playing&&DistanceToSegment(oldX,oldY,ball.x,ball.y,x,y)<radius*radius) {
            HitLightBall(ball);
        }
    }
    CheckLightContact(x,y,x,y);
}
}
