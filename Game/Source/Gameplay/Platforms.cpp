#include "Gameplay/GameSession.h"
#include "Gameplay/OriginalActors.h"
#include <algorithm>
#include <cmath>
#include <queue>
namespace Tomb {
void GameSession::InitializePlatforms() {
    platforms.clear();attachedPlatform=-1;
    // FindBrickNeighbours connects only equal direction markers, not all platform GIDs.
    for(int row=height-1;row>=0;--row)for(int col=0;col<width;++col) {
        const auto type=Tile(col,row);
        if(!IsPlatformTile(type))continue;
        MovingPlatform platform;platform.x=float(col);platform.y=float(row);
        platform.dx=type==78?1:type==79?-1:0;
        platform.dy=type==90?-1:type==91?1:0;
        std::queue<int> pending;pending.push(row*width+col);cells[row*width+col]=0;
        while(!pending.empty()) {
            const int index=pending.front();pending.pop();const int cx=index%width,cy=index/width;
            platform.bricks.push_back(PlatformBrick(cx-col,cy-row));
            const int dx[4]={-1,1,0,0},dy[4]={0,0,-1,1};
            for(int d=0;d<4;++d)if(Tile(cx+dx[d],cy+dy[d])==type) {
                const int next=(cy+dy[d])*width+cx+dx[d];cells[next]=0;pending.push(next);
            }
        }
        platforms.push_back(platform);
    }
}
bool GameSession::PlatformOccupies(float px,float py,int ignored) const {
    for(size_t i=0;i<platforms.size();++i)if(int(i)!=ignored)for(const auto& brick:platforms[i].bricks) {
        if(std::abs(px-platforms[i].x-brick.x)<.49999f&&std::abs(py-platforms[i].y-brick.y)<.49999f)return true;
    }
    return false;
}
bool GameSession::PlatformBlocksJump(int dx,int dy) const {
    for(const auto& platform:platforms)for(const auto& brick:platform.bricks) {
        const float bx=platform.x+brick.x-x,by=platform.y+brick.y-y;
        const float forward=bx*dx+by*dy,side=std::abs(bx*dy-by*dx);
        if(forward>0&&forward<=1.0001f&&side<.5f)return true;
    }
    return false;
}
void GameSession::AttachPlatform(int index,float bx,float by,int dx,int dy) {
    x=bx-dx;y=by-dy;
    // The native trail is detached before UpdateScaleRotation changes the
    // landing pose. A side capture must retain the jump's original heading.
    DetachPlayerTrail();
    if(dx!=directionX||dy!=directionY) {
        // StopByPlatformBrick: convert Unity's upward Y to map coordinates.
        const auto& platform=platforms[index];
        playerAnimation.scaleX=float(platform.dy?-directionX*platform.dy:directionY*platform.dx);
    }
    // Contact normal can differ from the jump direction when a platform moves
    // into the player. Orient the feet toward the actual supporting brick.
    playerAnimation.rotation=dx? -90.0f*dx : -90.0f-90.0f*dy;
    Stop();attachedPlatform=index;attachedRotor=-1;
    sounds.push_back(L"landAudio");SaveLightCheckpoint();
    CheckActorContact(x,y,x,y);CheckTeethContact(x,y,x,y);CheckMonkeyContact(x,y,x,y);CheckLightContact(x,y,x,y);
    CheckSnakeContact(x,y,x,y);
}
void GameSession::CheckPlatformLanding(float ax,float ay,float bx,float by) {
    if(!moving||state!=State::Playing)return;
    const int dx=directionX,dy=directionY;
    const float travel=std::abs(bx-ax)+std::abs(by-ay);
    float best=travel+.0001f,hitX=0,hitY=0;int hit=-1;
    for(size_t i=0;i<platforms.size();++i)for(const auto& brick:platforms[i].bricks) {
        const float px=platforms[i].x+brick.x,py=platforms[i].y+brick.y;
        const float forward=(px-ax)*dx+(py-ay)*dy;
        const float side=std::abs((px-ax)*dy-(py-ay)*dx);
        const float distance=std::max(0.0f,forward-1);
        if(forward>0&&side<.5f&&distance<=best){best=distance;hit=int(i);hitX=px;hitY=py;}
    }
    if(hit>=0)AttachPlatform(hit,hitX,hitY,dx,dy);
}
void GameSession::TickPlatforms() {
    using namespace OriginalActors;
    for(size_t i=0;i<platforms.size()&&state==State::Playing;++i) {
        auto& platform=platforms[i];
        platform.animation+=FixedStep();
        if(platform.animation>=1.0f/PlatformAnimationRate) {
            platform.animation-=1.0f/PlatformAnimationRate;
            platform.frame=(platform.frame+(platform.dx>0||platform.dy<0?1:2))%3;
        }
        if(platform.delay>0) {
            platform.delay=std::max(0.0f,platform.delay-FixedStep());
            if(platform.delay>.000001f)continue;
            platform.delay=0;platform.dx=-platform.dx;platform.dy=-platform.dy;
        }
        const float desired=PlatformSpeed/.12f*FixedStep();
        float step=desired;
        auto limit=[&](float px,float py,float ox,float oy) {
            const float forward=(ox-px)*platform.dx+(oy-py)*platform.dy;
            const float side=std::abs((ox-px)*platform.dy-(oy-py)*platform.dx);
            if(forward>0&&side<.49999f)step=std::min(step,std::max(0.0f,forward-1));
        };
        auto staticLimit=[&](float px,float py) {
            const int tx=int(std::round(px)),ty=int(std::round(py));
            for(int sy=ty-2;sy<=ty+2;++sy)for(int sx=tx-2;sx<=tx+2;++sx)
                if(StaticSolid(sx,sy)||Tile(sx,sy)==7)limit(px,py,float(sx),float(sy));
        };
        for(const auto& brick:platform.bricks) {
            const float px=platform.x+brick.x,py=platform.y+brick.y;
            staticLimit(px,py);
            // OnFixedUpdate explicitly skips every hit tagged "platform",
            // including bricks belonging to another moving platform.
            if(!moving&&attachedPlatform<0)limit(px,py,x,y);
        }
        if(attachedPlatform==int(i))staticLimit(x,y);
        const float stopVolume=GameplayAudio::Volume(x-platform.x,y-platform.y);
        const float moveX=platform.dx*step,moveY=platform.dy*step;
        platform.x+=moveX;platform.y+=moveY;
        if(checkpoint.valid&&checkpoint.platform==int(i)){checkpoint.x+=moveX;checkpoint.y+=moveY;}
        if(attachedPlatform==int(i)) {
            const float oldX=x,oldY=y;x+=moveX;y+=moveY;
            CheckActorContact(oldX,oldY,x,y);CheckTeethContact(oldX,oldY,x,y);CheckLightContact(oldX,oldY,x,y);
            CheckMonkeyContact(oldX,oldY,x,y);CheckSpikeContact(oldX,oldY,x,y);
            CheckSnakeContact(oldX,oldY,x,y);
            if(state==State::Playing)EnterCell(int(std::round(x)),int(std::round(y)));
        } else if(moving) {
            for(const auto& brick:platform.bricks) {
                const float px=platform.x+brick.x,py=platform.y+brick.y;
                const float forward=(x-px)*platform.dx+(y-py)*platform.dy;
                const float side=std::abs((x-px)*platform.dy-(y-py)*platform.dx);
                if(forward>0&&forward<1&&side<.5f){AttachPlatform(int(i),px,py,-platform.dx,-platform.dy);break;}
            }
        }
        if(step<desired-.00001f){platform.delay=PlatformCooldown;if(stopVolume>0)sounds.push_back(SoundCue(L"platformStopAudio",stopVolume));}
    }
}
}
