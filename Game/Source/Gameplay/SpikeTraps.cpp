#include "Gameplay/GameSession.h"
#include "Gameplay/TileRules.h"
#include "Gameplay/OriginalActors.h"
#include "Core/Collision.h"
#include <algorithm>
#include <cmath>
namespace Tomb {
namespace {
// A rotor carries the player diagonally, so use the actual swept segment.
bool Overlaps(float ax,float ay,float bx,float by,const SpikeTrap& trap,float half) {
    const float radius=OriginalActors::PlayerRadius/.12f;
    return Collision::SegmentBoxDistance2(ax,ay,bx,by,trap.x,trap.y,half)<radius*radius;
}
}
void GameSession::InitializeSpikes() {
    spikeTraps.clear();
    const int directions[4][2]={{0,-1},{-1,0},{1,0},{0,1}};
    for(int row=0;row<height;++row)for(int column=0;column<width;++column) {
        if(Tile(column,row)!=98)continue;
        for(const auto& direction:directions) {
            const int tx=column+direction[0],ty=row+direction[1];
            if(IsWall(Tile(tx,ty)))continue;
            SpikeTrap trap;trap.x=float(tx);trap.y=float(ty);trap.dx=direction[0];trap.dy=direction[1];
            spikeTraps.push_back(trap);
        }
    }
}
void GameSession::TickSpikes() {
    using namespace OriginalActors;
    for(auto& trap:spikeTraps) {
        if(!trap.Dangerous()||!Overlaps(x,y,x,y,trap,SpikeAttackHalf/.12f))trap.playerContact=false;
        if(trap.phase==0)continue;
        trap.remaining-=FixedStep();
        if(trap.remaining<=.000001f) {
            ++trap.phase;
            switch(trap.phase) {
            case 2:trap.remaining+=.06f;sounds.push_back(L"spikeOpenAudio");break;
            case 3:trap.remaining+=SpikeHold;break;
            case 4:trap.remaining+=.03f;sounds.push_back(L"spikeCloseAudio");break;
            default:trap.phase=0;trap.remaining=0;break;
            }
        }
    }
    CheckSpikeContact(x,y,x,y);
}
void GameSession::CheckSpikeContact(float ax,float ay,float bx,float by) {
    if(!gameplayActive||state!=State::Playing)return;
    for(auto& trap:spikeTraps) {
        if(trap.phase==0&&Overlaps(ax,ay,bx,by,trap,OriginalActors::SpikeTriggerHalf/.12f)) {
            trap.phase=1;trap.remaining=OriginalActors::SpikeWarmup;
        }
        if(trap.Dangerous()&&!trap.playerContact&&Overlaps(ax,ay,bx,by,trap,OriginalActors::SpikeAttackHalf/.12f)) {
            trap.playerContact=true;DamageByObstacle(trap.x,trap.y);return;
        }
    }
}
}
