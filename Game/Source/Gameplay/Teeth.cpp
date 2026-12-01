#include "Gameplay/GameSession.h"
#include "Gameplay/OriginalTeeth.h"
#include "Gameplay/OriginalActors.h"
#include <algorithm>
namespace Tomb {
void GameSession::InitializeTeeth() {
    teeth.clear();
    for(int row=height-1;row>=0;--row)for(int col=0;col<width;++col)if(Tile(col,row)==113||Tile(col,row)==115) {
        Teeth trap;trap.x=float(col);trap.y=float(row);trap.direction=Tile(col,row)==113?1:-1;teeth.push_back(trap);
    }
}
void GameSession::TickTeeth() {
    if(!PowerupActive(2))for(auto& trap:teeth)if(trap.alive) {
        trap.timer-=FixedStep();
        if(trap.timer<=.000001f){trap.timer+=1/OriginalTeeth::Rate;trap.frame=(trap.frame+1)%6;}
    }
    CheckTeethContact(x,y,x,y);
}
void GameSession::CheckTeethContact(float ax,float ay,float bx,float by) {
    if(state!=State::Playing)return;
    const float radius=(OriginalActors::PlayerRadius+OriginalTeeth::Radius)/.12f;
    for(auto& trap:teeth)if(trap.alive) {
        const float vx=bx-ax,vy=by-ay,length=vx*vx+vy*vy;
        const float t=length>0?std::max(0.0f,std::min(1.0f,((trap.x-ax)*vx+(trap.y-ay)*vy)/length)):0;
        const float dx=ax+t*vx-trap.x,dy=ay+t*vy-trap.y;
        if(dx*dx+dy*dy>=radius*radius)continue;
        if(!PowerupActive(2)&&!ConsumeShield()) {
            // ProcessCollider case 0x10 snaps an unprotected player to the tooth
            // before death. A protected/frozen hit removes it without reversal.
            x=trap.x;y=trap.y;Die();return;
        }
        trap.alive=false;
        const int tx=int(trap.x),ty=int(trap.y),wallX=tx+trap.direction;
        if(tx>=0&&tx<width&&ty>=0&&ty<height)cells[ty*width+tx]=0;
        if(wallX>=0&&wallX<width&&ty>=0&&ty<height)cells[ty*width+wallX]=114;
    }
}
}
